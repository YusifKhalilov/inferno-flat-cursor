#include "Driver.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <sstream>

#include <hyprland/src/debug/log/Logger.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>
#include <hyprland/src/output/Monitor.hpp>
#include <hyprland/src/pointer/PointerManager.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/state/MonitorState.hpp>

using namespace INFP;
using namespace std::chrono_literals;

namespace {
    constexpr float WARP_PX = 600.F; // a jump bigger than this between two motion events is a warp

    float secs(CDriver::Clock::duration d) {
        return std::chrono::duration<float>(d).count();
    }
}

CDriver::CDriver(SConfig cfg, std::function<void(const std::string&)> original, std::unique_ptr<INF::Engine> engine) :
    m_cfg(std::move(cfg)), m_original(std::move(original)), m_engine(std::move(engine)) {
    m_thread = std::thread([this] { workerMain(); });
}

CDriver::~CDriver() {
    {
        std::lock_guard lk(m_mx);
        m_quit = true;
    }
    m_cv.notify_all();
    if (m_thread.joinable())
        m_thread.join();
    if (m_timer) {
        m_timer->updateTimeout(std::nullopt);
        if (g_pEventLoopManager)
            g_pEventLoopManager->removeTimer(m_timer);
        m_timer.reset();
    }
}

bool CDriver::ensureTimer() {
    // made on first use: nothing touches the event loop while the plugin loads at start-up
    if (m_timer)
        return true;
    if (!g_pEventLoopManager)
        return false;
    m_timer = makeShared<CEventLoopTimer>(std::nullopt, [this](SP<CEventLoopTimer>, void*) { tick(); }, nullptr);
    g_pEventLoopManager->addTimer(m_timer);
    return true;
}

// ---------------------------------------------------------------------------
// worker

void CDriver::workerMain() {
    auto& engine = m_engine;
    Frame back;
    auto  lastDebug = Clock::now() - 1s;
    for (;;) {
        Job job;
        {
            std::unique_lock lk(m_mx);
            m_cv.wait(lk, [this] { return m_quit || m_hasJob; });
            if (m_quit)
                return;
            job      = std::move(m_job);
            m_hasJob = false;
            m_busy   = true;
        }

        const auto T0 = Clock::now();
        engine->configure(job.set);
        engine->step(job.in);
        const int P = engine->pixelSize();
        back.px.resize(static_cast<size_t>(P) * P * 4);
        engine->render(back.px.data(), P * 4);
        back.P   = P;
        back.L   = engine->logicalSize();
        back.H   = engine->hotspot();
        back.fps = engine->desiredFps(job.maxFps);
        if (T0 - lastDebug > 500ms) {
            back.debug = engine->debug();
            lastDebug  = T0;
        } else
            back.debug.clear();
        back.ns = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - T0).count());

        {
            std::lock_guard lk(m_mx);
            std::swap(back, m_result);
            m_hasResult = true;
            m_busy      = false;
        }
    }
}

// ---------------------------------------------------------------------------
// ownership

INF::Settings CDriver::settings() {
    float maxScale = 1.F; // same rule as CCursorManager::updateTheme
    for (auto const& m : State::monitorState()->monitors())
        if (m && m->m_scale > maxScale)
            maxScale = m->m_scale;

    float nominal = static_cast<float>(m_cfg.size->value());
    if (nominal <= 0.F)
        nominal = Pointer::Cursor::mgr()->getScaledSize() / maxScale;
    if (nominal <= 0.F)
        nominal = 24.F;

    INF::Settings s;
    s.cursorSize   = nominal;
    s.scale        = maxScale;
    s.glyphScale   = std::clamp(static_cast<float>(m_cfg.glyphScale->value()), 0.5F, 3.F);
    s.flicker       = std::clamp(static_cast<float>(m_cfg.flicker->value()), 0.F, 2.F);
    s.tongues        = m_cfg.tongues->value();
    s.fx           = std::clamp(static_cast<float>(m_cfg.fx->value()), 0.F, 2.F);
    s.motion       = std::clamp(static_cast<float>(m_cfg.motion->value()), 0.F, 3.F);
    s.ambient      = m_cfg.ambient->value();
    s.clickEffects = m_cfg.clickEffects->value();
    s.particles    = m_cfg.particles->value();
    return s;
}

float CDriver::maxFps() const {
    const auto CFG = m_cfg.fps->value();
    if (CFG > 0)
        return std::clamp(static_cast<float>(CFG), 10.F, 360.F);
    float hz = 60.F;
    for (auto const& m : State::monitorState()->monitors())
        if (m && m->m_refreshRate > hz)
            hz = m->m_refreshRate;
    return std::clamp(hz, 30.F, 240.F);
}

bool CDriver::isOurs(const Aquamarine::IBuffer* b) const {
    if (!b)
        return false;
    for (auto const& o : m_bufs)
        if (o && o.get() == b)
            return true;
    return false;
}

bool CDriver::onShapeName(const std::string& name) {
    m_lastName      = name;
    m_enabledSeen   = m_cfg.enabled->value();
    const auto SHAPE = INF::shapeFromName(name);
    if (!SHAPE || !m_cfg.enabled->value() || !ensureTimer()) {
        if (m_owned)
            release();
        return false;
    }

    m_shape          = *SHAPE;
    const bool STILL = m_owned && m_lastPushed && Pointer::mgr()->currentCursorImage().pBuffer.get() == m_lastPushed;
    if (!STILL)
        takeOwnership();
    else
        wake();
    return true;
}

void CDriver::onClientSurface() {
    if (m_owned) {
        release();
        m_wasHidden = false;
    }
}

void CDriver::takeOwnership() {
    const bool WAS = m_owned;
    m_owned        = true;
    m_lastPushed   = nullptr;
    // the theme's own animation timer would overwrite our frames
    Pointer::Cursor::mgr()->setAnimationTimer(0, 0);
    if (!WAS) {
        queue({.kind = INF::Ev::IGNITE, .x = m_wasHidden ? 1.F : 0.F});
        if (m_submap)
            queue({.kind = INF::Ev::SUBMAP, .x = 1.F});
        m_wasHidden = false;
    }
    // show the last frame at once rather than whatever was there, then go on
    if (m_shown.P > 0 && m_bufs[0])
        present(m_shown);
    tick();
}

void CDriver::release() {
    m_owned      = false;
    m_lastPushed = nullptr;
    m_buttons    = 0;
    if (m_timer)
        m_timer->updateTimeout(std::nullopt);
}

void CDriver::prime() {
    m_enabledSeen = m_cfg.enabled->value();
    if (m_owned || !m_enabledSeen || !g_pHyprRenderer)
        return;
    // only when Hyprland itself shows a themed image: not hidden, not a client surface
    const auto& IMG = Pointer::mgr()->currentCursorImage();
    if (!IMG.pBuffer || IMG.surface)
        return;
    const std::string NAME = g_pHyprRenderer->m_lastCursorData.name;
    if (INF::shapeFromName(NAME))
        Pointer::Cursor::mgr()->setCursorFromName(NAME); // goes through our hook
}

void CDriver::onConfigReloaded() {
    if (!m_owned) {
        prime(); // e.g. the reload right after the plugin is loaded
        return;
    }
    if (!m_cfg.enabled->value()) {
        release();
        m_original(m_lastName);
        return;
    }
    wake();
}

void CDriver::onLayoutChanged() {
    // CCursorManager::updateTheme() runs on the same event: pick up the new
    // scale on the next tick
    if (m_owned)
        schedule(Clock::duration::zero());
}

void CDriver::shutdown() {
    const auto* SHOWN   = Pointer::mgr()->currentCursorImage().pBuffer.get();
    const auto  HELD    = Pointer::Cursor::mgr()->getCursorBuffer();
    const bool  SHOWING = isOurs(SHOWN);
    const bool  MGR     = isOurs(HELD.get());

    release();
    {
        std::lock_guard lk(m_mx);
        m_quit = true;
    }
    m_cv.notify_all();
    if (m_thread.joinable())
        m_thread.join();

    if (SHOWING || MGR) {
        // the hooks are gone: this is Hyprland's own setCursorFromName
        const std::string NAME = INF::shapeFromName(m_lastName) ? m_lastName : std::string{"left_ptr"};
        Pointer::Cursor::mgr()->setCursorFromName(NAME);
        if (!SHOWING)
            Pointer::mgr()->resetCursorImage(); // the cursor was hidden: keep it hidden
    }
    m_bufs = {};
}

// ---------------------------------------------------------------------------
// input

void CDriver::queue(INF::Event e) {
    if (m_events.size() < 64)
        m_events.push_back(e);
}

void CDriver::wake() {
    // the arrow is coasting at a low rate: answer this input right away
    if (m_owned && m_timer && m_timer->leftUs() > 1.e6F / maxFps())
        schedule(Clock::duration::zero());
}

void CDriver::onMove(const Vector2D& pos) {
    if (!m_havePos) {
        m_havePos = true;
        m_lastPos = pos;
        return;
    }
    const Vector2D D = pos - m_lastPos;
    m_lastPos        = pos;

    if (!m_owned) {
        // enabled at runtime (`hyprctl eval`, no config.reloaded): take over on the next motion
        if (!m_enabledSeen && m_cfg.enabled->value())
            prime();
        return;
    }
    if (std::abs(D.x) > WARP_PX || std::abs(D.y) > WARP_PX)
        return; // a warp, not a motion: no streak across the screen
    m_moved.x += static_cast<float>(D.x);
    m_moved.y += static_cast<float>(D.y);
    wake();
}

void CDriver::onButton(const IPointer::SButtonEvent& e) {
    int b = -1;
    switch (e.button) {
        case 0x110: b = 0; break; // BTN_LEFT
        case 0x111: b = 1; break; // BTN_RIGHT
        case 0x112: b = 2; break; // BTN_MIDDLE
        default: b = 0; break;    // side buttons burn like a left click
    }
    const uint32_t BIT = 1U << (e.button & 31);
    if (e.state == WL_POINTER_BUTTON_STATE_PRESSED) {
        m_buttons |= BIT;
        if (m_owned)
            queue({.kind = INF::Ev::PRESS, .button = b});
    } else {
        if (!(m_buttons & BIT))
            return;
        m_buttons &= ~BIT;
        if (m_owned)
            queue({.kind = INF::Ev::RELEASE, .button = b});
    }
    wake();
}

void CDriver::onAxis(const IPointer::SAxisEvent& e) {
    if (!m_owned)
        return;
    float n = e.deltaDiscrete != 0 ? static_cast<float>(e.deltaDiscrete) / 120.F : static_cast<float>(e.delta) / 15.F;
    n       = std::clamp(n, -4.F, 4.F);
    if (std::abs(n) < 0.02F)
        return;
    if (e.axis == WL_POINTER_AXIS_HORIZONTAL_SCROLL)
        queue({.kind = INF::Ev::SCROLL, .x = n});
    else
        queue({.kind = INF::Ev::SCROLL, .y = n});
    wake();
}

void CDriver::onDesktopEvent(INF::Ev kind, float x) {
    if (!m_owned || !m_cfg.eventEffects->value())
        return;
    queue({.kind = kind, .x = x});
    wake();
}

void CDriver::onWorkspace(int64_t id) {
    const int64_t OLD = m_workspace;
    m_workspace       = id;
    if (OLD < 0 || OLD == id)
        return;
    onDesktopEvent(INF::Ev::GUST, id > OLD ? -1.F : 1.F); // the air rushes the other way
}

void CDriver::onSubmap(const std::string& name) {
    m_submap = !name.empty() && name != "reset";
    if (m_owned && m_cfg.eventEffects->value()) {
        queue({.kind = INF::Ev::SUBMAP, .x = m_submap ? 1.F : 0.F});
        wake();
    }
}

// ---------------------------------------------------------------------------
// frames

void CDriver::schedule(Clock::duration d) {
    if (m_timer)
        m_timer->updateTimeout(std::chrono::duration_cast<Time::steady_dur>(d));
}

void CDriver::present(Frame& f) {
    if (f.P <= 0 || f.px.size() < static_cast<size_t>(f.P) * f.P * 4)
        return;
    const float    SCALE = static_cast<float>(f.P) / f.L;
    const Vector2D HOT   = {f.H.x, f.H.y};
    if (m_bufP != f.P || !m_bufs[0]) {
        std::vector<uint8_t> zeros(static_cast<size_t>(f.P) * f.P * 4, 0);
        for (auto& b : m_bufs)
            b = makeShared<Pointer::Cursor::CCursorBuffer>(zeros.data(), Vector2D{static_cast<double>(f.P), static_cast<double>(f.P)}, HOT * SCALE);
        m_bufP = f.P;
    }
    // never rewrite the buffer Hyprland is showing (or may still be uploading)
    m_bufIdx      = (m_bufIdx + 1) % m_bufs.size();
    const Buf& B  = m_bufs[m_bufIdx];
    // beginDataPtr's third value is the row stride, not the size of the data
    auto [ptr, fmt, stride] = B->beginDataPtr(0);
    const size_t ROW        = static_cast<size_t>(f.P) * 4;
    if (ptr && stride >= ROW)
        for (int y = 0; y < f.P; ++y)
            std::memcpy(ptr + y * stride, f.px.data() + y * ROW, ROW);
    B->endDataPtr();

    const auto T0 = Clock::now();
    Pointer::Cursor::mgr()->setCursorBuffer(B, HOT, SCALE);
    m_pushNs += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - T0).count());
    m_lastPushed = B.get();
    m_pushes++;
}

void CDriver::tick() {
    const auto NOW = Clock::now();
    m_ticks++;
    if (!m_owned)
        return;

    // Someone replaced or hid the image without going through our hooks
    // (hide-on-keypress, inactive timeout, ...). Stop until Hyprland asks
    // for a named shape again.
    if (m_lastPushed && Pointer::mgr()->currentCursorImage().pBuffer.get() != m_lastPushed) {
        const auto& IMG = Pointer::mgr()->currentCursorImage();
        m_wasHidden     = !IMG.pBuffer && !IMG.surface;
        release();
        return;
    }
    if (!m_cfg.enabled->value()) {
        release();
        m_enabledSeen = false;
        m_original(m_lastName);
        return;
    }

    bool  got = false, busy = false;
    Frame fresh;
    {
        std::lock_guard lk(m_mx);
        if (m_hasResult) {
            std::swap(fresh, m_result);
            m_hasResult = false;
            got         = true;
        }
        busy = m_busy || m_hasJob;
    }
    if (got) {
        m_frames++;
        m_workNs += fresh.ns;
        if (!fresh.debug.empty())
            m_debug = fresh.debug;
        m_wantFps = fresh.fps;
        // keep the old pixel storage around for the worker's next swap
        std::swap(m_shown, fresh);
        present(m_shown);
        if (!fresh.px.empty()) {
            std::lock_guard lk(m_mx);
            if (m_result.px.empty())
                std::swap(m_result.px, fresh.px);
        }
    }

    const float MAXFPS = maxFps();
    if (!busy) {
        Job job;
        job.set       = settings();
        job.maxFps    = MAXFPS;
        job.in.dt     = m_submitted ? std::clamp(secs(NOW - m_lastSubmit), 1e-3F, 0.05F) : 1.F / MAXFPS;
        job.in.moved  = m_moved;
        job.in.shape  = m_shape;
        job.in.events = std::move(m_events);
        m_events.clear();
        m_moved      = {};
        m_lastSubmit = NOW;
        m_submitted  = true;
        {
            std::lock_guard lk(m_mx);
            m_job    = std::move(job);
            m_hasJob = true;
        }
        m_cv.notify_one();
    } else
        m_skips++;

    if (!m_lastPushed || busy) {
        schedule(2ms); // first frame of a take-over, or the worker is behind: look again soon
        return;
    }
    const float FPS = std::clamp(std::min(m_wantFps, MAXFPS), 10.F, MAXFPS);
    schedule(std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(1.F / FPS)));
}

// ---------------------------------------------------------------------------

std::string CDriver::status() const {
    return std::format("inferno: enabled {} owned {} shape '{}' fps {:.0f}/{:.0f}\n"
                       "frames {} pushes {} skipped {} avg work {:.0f} us, setCursorBuffer {:.0f} us\n{}\n",
                       m_cfg.enabled->value(), m_owned, m_lastName, std::min(m_wantFps, maxFps()), maxFps(), m_frames, m_pushes, m_skips,
                       m_frames ? static_cast<double>(m_workNs) / static_cast<double>(m_frames) / 1000.0 : 0.0,
                       m_pushes ? static_cast<double>(m_pushNs) / static_cast<double>(m_pushes) / 1000.0 : 0.0, m_debug);
}

std::string CDriver::command(const std::string& req) {
    std::istringstream in(req);
    std::string        self, what, arg;
    in >> self >> what >> arg;
    if (what.empty() || what == "status")
        return status();
    if (what == "dump") {
        // the last frame pushed, as a PAM image (RGBA, premultiplied)
        if (m_shown.P <= 0 || arg.empty())
            return "inferno: usage: dump /path/to/file.pam (needs a frame)\n";
        FILE* f = std::fopen(arg.c_str(), "wb");
        if (!f)
            return "inferno: cannot write " + arg + "\n";
        std::fprintf(f, "P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n", m_shown.P, m_shown.P);
        for (size_t i = 0; i + 3 < m_shown.px.size(); i += 4) {
            const uint8_t RGBA[4] = {m_shown.px[i + 2], m_shown.px[i + 1], m_shown.px[i], m_shown.px[i + 3]};
            std::fwrite(RGBA, 1, 4, f);
        }
        std::fclose(f);
        return std::format("inferno: wrote {}x{} frame, hotspot {:.0f},{:.0f}\n", m_shown.P, m_shown.P, m_shown.H.x, m_shown.H.y);
    }
    if (!m_owned)
        return "inferno: the inferno is not the cursor right now\n";
    if (what == "burst" || what == "click") {
        const int B = arg == "right" ? 1 : arg == "middle" ? 2 : 0;
        queue({.kind = INF::Ev::PRESS, .button = B});
        queue({.kind = INF::Ev::RELEASE, .button = B});
    } else if (what == "press" || what == "release") {
        // a held click, for testing the hold / release effects from a shell
        const int B = arg == "right" ? 1 : arg == "middle" ? 2 : 0;
        queue({.kind = what == "press" ? INF::Ev::PRESS : INF::Ev::RELEASE, .button = B});
    } else if (what == "gust")
        queue({.kind = INF::Ev::GUST, .x = arg.empty() ? 1.F : std::clamp(std::strtof(arg.c_str(), nullptr), -1.F, 1.F)});
    else if (what == "ignite")
        queue({.kind = INF::Ev::IGNITE, .x = 1.F});
    else if (what == "open")
        queue({.kind = INF::Ev::WINDOW_OPEN});
    else if (what == "close")
        queue({.kind = INF::Ev::WINDOW_CLOSE});
    else if (what == "urgent")
        queue({.kind = INF::Ev::URGENT});
    else
        return "usage: hyprctl inferno [status | dump FILE.pam | burst [left|right|middle] | press | release | gust [-1..1] | ignite | open | close | urgent]\n";
    wake();
    return "ok\n";
}
