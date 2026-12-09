// inferno.so: Inferno Flat, a living flat-design flame as the mouse cursor, for Hyprland.
//
// Hooks CCursorManager::setCursorFromName / setCursorSurface to learn which
// cursor shape is wanted. Every named shape (arrow, link hand, text, resize,
// wait, ...) is drawn by the engine; every cursor a client draws itself is left
// to Hyprland. The engine draws every frame procedurally: no assets.

#include "Driver.hpp"


#include <hyprland/src/debug/log/Logger.hpp>
#include <hyprland/src/desktop/Workspace.hpp>
#include <hyprland/src/event/EventBus.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/pointer/cursor/CursorManager.hpp>

extern "C" {
#include <lua.h>
}

using namespace INFP;

namespace {
    HANDLE                           g_handle = nullptr;
    UP<CDriver>                      g_driver;
    SConfig                          g_cfg;

    CFunctionHook*                   g_hookName    = nullptr;
    CFunctionHook*                   g_hookSurface = nullptr;

    std::vector<CHyprSignalListener> g_listeners;
    SP<SHyprCtlCommand>              g_ctl;

    using FnSetName    = void (*)(Pointer::Cursor::CCursorManager*, const std::string&);
    using FnSetSurface = void (*)(Pointer::Cursor::CCursorManager*, SP<Desktop::View::CWLSurface>, const Vector2D&);

    void callOriginalName(const std::string& name) {
        if (g_hookName && g_hookName->m_original)
            rc<FnSetName>(g_hookName->m_original)(Pointer::Cursor::mgr().get(), name);
        else
            Pointer::Cursor::mgr()->setCursorFromName(name);
    }

    void hkSetCursorFromName(Pointer::Cursor::CCursorManager* thisptr, const std::string& name) {
        if (g_driver && g_driver->onShapeName(name))
            return;
        rc<FnSetName>(g_hookName->m_original)(thisptr, name);
    }

    void hkSetCursorSurface(Pointer::Cursor::CCursorManager* thisptr, SP<Desktop::View::CWLSurface> surf, const Vector2D& hotspot) {
        if (g_driver)
            g_driver->onClientSurface();
        rc<FnSetSurface>(g_hookSurface->m_original)(thisptr, surf, hotspot);
    }

    CFunctionHook* hookMember(const std::string& shortName, const std::string& demangledPrefix, void* dest) {
        for (auto const& m : HyprlandAPI::findFunctionsByName(g_handle, shortName)) {
            if (!m.demangled.starts_with(demangledPrefix))
                continue;
            auto* hook = HyprlandAPI::createFunctionHook(g_handle, m.address, dest);
            if (hook && hook->hook())
                return hook;
            if (hook)
                HyprlandAPI::removeFunctionHook(g_handle, hook);
            return nullptr;
        }
        return nullptr;
    }

    int luaPush(lua_State* L, const std::string& s) {
        lua_pushlstring(L, s.c_str(), s.size());
        return 1;
    }

    // hl.plugin.inferno.status(): also lets a config test
    // `if hl.plugin.inferno then ... end` before setting plugin options
    int luaStatus(lua_State* L) {
        return luaPush(L, g_driver ? g_driver->status() : "inferno: not running\n");
    }

    int luaBurst(lua_State* L) {
        return luaPush(L, g_driver ? g_driver->command("inferno burst") : "inferno: not running\n");
    }

    void fail(const std::string& why) {
        HyprlandAPI::addNotification(g_handle, "[inferno] " + why, CHyprColor{1.0, 0.2, 0.2, 1.0}, 8000);
        throw std::runtime_error("[inferno] " + why);
    }
}

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    g_handle = handle;

    const std::string HASH        = __hyprland_api_get_hash();
    const std::string CLIENT_HASH = __hyprland_api_get_client_hash();
    if (HASH != CLIENT_HASH)
        fail("built for a different Hyprland (" + CLIENT_HASH + " vs " + HASH + "): rebuild with make");

    using namespace Config::Values;
    g_cfg.enabled      = makeShared<CBoolValue>("plugin:inferno:enabled", "the inferno is the cursor", true);
    g_cfg.size         = makeShared<CIntValue>("plugin:inferno:size", "cursor size in logical px, 0 = follow the cursor size", 0, SIntValueOptions{.min = 0, .max = 256});
    g_cfg.glyphScale   = makeShared<CFloatValue>("plugin:inferno:glyph_scale", "glyph size relative to the cursor size", 1.25F, SFloatValueOptions{.min = 0.5F, .max = 3.F});
    g_cfg.fx           = makeShared<CFloatValue>("plugin:inferno:fx", "strength of the live effects, 0 = none", 1.0F, SFloatValueOptions{.min = 0.F, .max = 2.F});
    g_cfg.flicker       = makeShared<CFloatValue>("plugin:inferno:flicker", "flame flicker, sway and breathing at rest", 1.0F, SFloatValueOptions{.min = 0.F, .max = 2.F});
    g_cfg.motion       = makeShared<CFloatValue>("plugin:inferno:motion", "how strongly motion stretches the flame, swings its tongues behind it and sheds embers, 0 = never", 1.0F, SFloatValueOptions{.min = 0.F, .max = 3.F});
    g_cfg.fps          = makeShared<CIntValue>("plugin:inferno:fps", "highest frame rate of the effects, 0 = the fastest monitor's refresh rate", 0, SIntValueOptions{.min = 0, .max = 360});
    g_cfg.clickEffects = makeShared<CBoolValue>("plugin:inferno:click_effects", "squash, flame rings and sparks on clicks; hold heat and release flares; scroll gusts", true);
    g_cfg.particles    = makeShared<CBoolValue>("plugin:inferno:particles", "live sparks (bursts, shedding, gathering)", true);
    g_cfg.eventEffects = makeShared<CBoolValue>("plugin:inferno:event_effects", "react to windows opening / closing, workspaces, urgency, submaps", true);
    g_cfg.ambient      = makeShared<CBoolValue>("plugin:inferno:ambient", "embers rising off the flame tips at rest", true);
    g_cfg.tongues        = makeShared<CBoolValue>("plugin:inferno:tongues", "flame tongues streaming off the glyphs", true);

    for (SP<IValue> v : std::initializer_list<SP<IValue>>{g_cfg.enabled, g_cfg.size, g_cfg.glyphScale, g_cfg.fx, g_cfg.flicker, g_cfg.motion, g_cfg.fps, g_cfg.clickEffects,
                                                         g_cfg.particles, g_cfg.eventEffects, g_cfg.ambient, g_cfg.tongues}) {
        if (!HyprlandAPI::addConfigValueV2(handle, v))
            fail(std::string{"cannot register config value "} + v->name());
    }

    auto engine = std::make_unique<INF::Engine>();
    g_driver = makeUnique<CDriver>(g_cfg, callOriginalName, std::move(engine));

    g_hookName    = hookMember("setCursorFromName", "Pointer::Cursor::CCursorManager::setCursorFromName", rc<void*>(&hkSetCursorFromName));
    g_hookSurface = hookMember("setCursorSurface", "Pointer::Cursor::CCursorManager::setCursorSurface", rc<void*>(&hkSetCursorSurface));
    if (!g_hookName || !g_hookSurface) {
        if (g_hookName)
            HyprlandAPI::removeFunctionHook(handle, g_hookName);
        if (g_hookSurface)
            HyprlandAPI::removeFunctionHook(handle, g_hookSurface);
        g_hookName = g_hookSurface = nullptr;
        g_driver.reset();
        fail("could not hook CCursorManager (Hyprland internals changed?)");
    }

    // listen only: never touch info.cancelled
    auto& EV = Event::bus()->m_events;
    g_listeners.push_back(EV.input.mouse.move.listen([](Vector2D pos, Event::SCallbackInfo&) {
        if (g_driver)
            g_driver->onMove(pos);
    }));
    g_listeners.push_back(EV.input.mouse.button.listen([](IPointer::SButtonEvent e, Event::SCallbackInfo&) {
        if (g_driver)
            g_driver->onButton(e);
    }));
    g_listeners.push_back(EV.input.mouse.axis.listen([](IPointer::SAxisEvent e, Event::SCallbackInfo&) {
        if (g_driver)
            g_driver->onAxis(e);
    }));
    g_listeners.push_back(EV.window.open.listen([](PHLWINDOW) {
        if (g_driver)
            g_driver->onDesktopEvent(INF::Ev::WINDOW_OPEN);
    }));
    g_listeners.push_back(EV.window.close.listen([](PHLWINDOW) {
        if (g_driver)
            g_driver->onDesktopEvent(INF::Ev::WINDOW_CLOSE);
    }));
    g_listeners.push_back(EV.window.urgent.listen([](PHLWINDOW) {
        if (g_driver)
            g_driver->onDesktopEvent(INF::Ev::URGENT);
    }));
    g_listeners.push_back(EV.workspace.active.listen([](PHLWORKSPACE ws) {
        if (g_driver && ws && !ws->m_isSpecialWorkspace)
            g_driver->onWorkspace(ws->m_id);
    }));
    g_listeners.push_back(EV.keybinds.submap.listen([](const std::string& name) {
        if (g_driver)
            g_driver->onSubmap(name);
    }));
    g_listeners.push_back(EV.config.reloaded.listen([] {
        if (g_driver)
            g_driver->onConfigReloaded();
    }));
    g_listeners.push_back(EV.monitor.layoutChanged.listen([] {
        if (g_driver)
            g_driver->onLayoutChanged();
    }));

    g_ctl = HyprlandAPI::registerHyprCtlCommand(handle,
                                                SHyprCtlCommand{
                                                    .name  = "inferno",
                                                    .exact = false,
                                                    .fn    = [](eHyprCtlOutputFormat, std::string req) -> std::string {
                                                        return g_driver ? g_driver->command(req) : "inferno: not running\n";
                                                    },
                                                });

    // only offered under a Lua config
    HyprlandAPI::addLuaFunction(handle, "inferno", "status", luaStatus);
    HyprlandAPI::addLuaFunction(handle, "inferno", "burst", luaBurst);

    Log::logger->log(Log::DEBUG, "[inferno] loaded");
    return {"inferno", "Inferno Flat: a living flat flame as the cursor", "inferno", "1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    // Hyprland removes hooks only after this returns; they must be gone
    // first so shutdown() can call the real setCursorFromName.
    if (g_hookName)
        HyprlandAPI::removeFunctionHook(g_handle, g_hookName);
    if (g_hookSurface)
        HyprlandAPI::removeFunctionHook(g_handle, g_hookSurface);
    g_hookName = g_hookSurface = nullptr;

    g_listeners.clear();

    if (g_ctl)
        HyprlandAPI::unregisterHyprCtlCommand(g_handle, g_ctl);
    g_ctl.reset();

    if (g_driver) {
        g_driver->shutdown(); // restores Hyprland's own cursor image
        g_driver.reset();     // removes the timer
    }
}
