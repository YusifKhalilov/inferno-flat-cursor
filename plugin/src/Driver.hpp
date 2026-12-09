#pragma once

// Drives the Inferno Flat engine inside Hyprland.
//
// The main thread owns everything Hyprland touches: it gathers input, decides
// whether the inferno is the cursor right now, and pushes finished frames with
// CCursorManager::setCursorBuffer. A worker thread owns the engine and does the
// simulation and compositing, one frame behind, so the compositor never waits
// on the cursor.

#include "../../engine/inferno.hpp"

#include <array>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <hyprland/src/config/values/types/BoolValue.hpp>
#include <hyprland/src/config/values/types/FloatValue.hpp>
#include <hyprland/src/config/values/types/IntValue.hpp>
#include <hyprland/src/devices/IPointer.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopTimer.hpp>
#include <hyprland/src/pointer/cursor/CursorManager.hpp>

namespace INFP {

    struct SConfig {
        SP<Config::Values::CBoolValue>  enabled;
        SP<Config::Values::CIntValue>   size;
        SP<Config::Values::CFloatValue> glyphScale;
        SP<Config::Values::CFloatValue> fx;
        SP<Config::Values::CFloatValue> flicker;
        SP<Config::Values::CFloatValue> motion;
        SP<Config::Values::CIntValue>   fps;
        SP<Config::Values::CBoolValue>  clickEffects;
        SP<Config::Values::CBoolValue>  particles;
        SP<Config::Values::CBoolValue>  eventEffects;
        SP<Config::Values::CBoolValue>  ambient;
        SP<Config::Values::CBoolValue>  tongues;
    };

    class CDriver {
      public:
        using Clock = std::chrono::steady_clock;

        CDriver(SConfig cfg, std::function<void(const std::string&)> originalSetCursorFromName, std::unique_ptr<INF::Engine> engine);
        ~CDriver();

        // Hook entry: true if the engine takes this shape (the caller must then NOT
        // call the original), false to let Hyprland draw it.
        bool        onShapeName(const std::string& name);
        // a client surface (or nothing) is now the cursor
        void        onClientSurface();

        void        onMove(const Vector2D& pos);
        void        onButton(const IPointer::SButtonEvent& e);
        void        onAxis(const IPointer::SAxisEvent& e);
        // window / workspace / submap feedback
        void        onDesktopEvent(INF::Ev kind, float x = 0.F);
        void        onWorkspace(int64_t id);
        void        onSubmap(const std::string& name);
        void        onConfigReloaded();
        void        onLayoutChanged();

        std::string status() const;
        // `hyprctl inferno ...`
        std::string command(const std::string& req);

        // Puts Hyprland's own cursor back and stops the worker. Call after the
        // hooks are removed.
        void        shutdown();

      private:
        using Buf = SP<Pointer::Cursor::CCursorBuffer>;

        struct Job {
            INF::Settings   set;
            INF::FrameInput in;
            float          maxFps = 144.F;
        };
        struct Frame {
            int                  P = 0;
            float                L = 0.F;
            INF::V2               H;
            std::vector<uint8_t> px;
            float                fps = 60.F;
            std::string          debug;
            uint64_t             ns = 0;
        };

        bool               ensureTimer();
        void               takeOwnership();
        void               release();
        void               prime();
        void               queue(INF::Event e);
        void               wake();
        INF::Settings       settings();
        float              maxFps() const;
        void               tick();
        void               present(Frame& f);
        void               schedule(Clock::duration d);
        void               workerMain();
        bool               isOurs(const Aquamarine::IBuffer* b) const;

        SConfig            m_cfg;
        std::function<void(const std::string&)> m_original;
        SP<CEventLoopTimer> m_timer;

        // ownership
        bool               m_owned       = false;
        bool               m_enabledSeen = false;
        bool               m_wasHidden   = true; // the first appearance is an ignition too
        std::string        m_lastName;
        INF::Shape          m_shape = INF::Shape::ARROW;

        // gathered input for the next frame
        INF::V2             m_moved;
        std::vector<INF::Event> m_events;
        Vector2D           m_lastPos;
        bool               m_havePos     = false;
        Clock::time_point  m_lastSubmit  = {};
        bool               m_submitted   = false;
        uint32_t           m_buttons     = 0;
        int64_t            m_workspace   = -1;
        bool               m_submap      = false;

        // output
        std::array<Buf, 3> m_bufs;
        size_t             m_bufIdx     = 0;
        int                m_bufP       = 0;
        const Aquamarine::IBuffer* m_lastPushed = nullptr;
        float              m_wantFps    = 60.F;
        Frame              m_shown;

        // worker
        std::unique_ptr<INF::Engine> m_engine;
        std::thread              m_thread;
        mutable std::mutex       m_mx;
        std::condition_variable  m_cv;
        bool                     m_quit      = false;
        bool                     m_hasJob    = false;
        bool                     m_busy      = false;
        bool                     m_hasResult = false;
        Job                      m_job;
        Frame                    m_result;

        // stats
        uint64_t           m_ticks = 0, m_pushes = 0, m_frames = 0, m_skips = 0;
        uint64_t           m_workNs = 0, m_pushNs = 0;
        std::string        m_debug;
    };
}
