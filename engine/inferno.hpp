#pragma once

// Inferno Flat: a living flat-design flame as the mouse cursor.
//
// Every cursor shape is a 2D signed distance field: a crisp glyph (dart arrow,
// hand, I-beam, diamond crosshair, arrows, ...) smooth-unioned with flame
// tongues that stream off its trailing edges like a comet's tail. Each sample
// also carries a heat value; heat is mapped through one flat palette, white-hot
// yellow through orange and red to crimson and deep magenta. On top lie flat
// flame layers that flow through the body from the hot end to the cool end, a
// dark rim on the lower right and a hot rim on the upper left, ember sparks,
// a dark outline and a soft shadow for contrast on any background.
//
// It never stops moving: the flames flow, the tongues flicker and sway, embers
// rise off their tips and the heat breathes. Live input deforms it: motion
// stretches it and swings the tongues round to trail behind it (and longer),
// fast motion sheds embers, hovering a link turns it into a hand whose fire
// burns twice as fast with pulsing spark marks, a press squashes it and throws
// a flame ring and sparks, holding heats it towards white and pulls sparks in,
// releasing springs it back with a flare of streaking sparks.
//
// All deformation is anchored at the hotspot: the clicking point never moves.
// Every idle animation is exactly periodic over LOOP seconds (the Xcursor loop).
//
// No Hyprland dependency: the plugin drives it from a worker thread and the
// preview tool renders it offline (contact sheets, Xcursor export).

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace INF {

    struct V2 {
        float x = 0.F, y = 0.F;
    };

    enum class Shape : uint8_t {
        ARROW = 0,
        POINTER,
        TEXT,
        VTEXT,
        WAIT,
        PROGRESS,
        CROSSHAIR,
        MOVE,
        GRAB,
        GRABBING,
        NOT_ALLOWED,
        HELP,
        CONTEXT_MENU,
        COPY,
        ALIAS,
        CELL,
        ZOOM_IN,
        ZOOM_OUT,
        RESIZE_NS,
        RESIZE_EW,
        RESIZE_NWSE,
        RESIZE_NESW,
        COL_RESIZE,
        ROW_RESIZE,
        COUNT,
    };

    std::optional<Shape>                       shapeFromName(std::string_view name);
    const char*                                shapeName(Shape s);
    std::vector<std::pair<std::string, Shape>> allShapeNames();

    enum class Ev : uint8_t {
        PRESS,        // button: 0 left, 1 right, 2 middle
        RELEASE,      // button
        SCROLL,       // x, y: notches (+y = scrolled down)
        GUST,         // x: workspace change direction (-1 / 1)
        WINDOW_OPEN,  //
        WINDOW_CLOSE, //
        URGENT,       //
        SUBMAP,       // x > 0: a submap is active
        IGNITE,       // x > 0: the cursor (re)appears from nothing
    };

    struct Event {
        Ev    kind   = Ev::PRESS;
        int   button = 0;
        float x = 0.F, y = 0.F;
    };

    // every idle animation repeats exactly after this many seconds (the Xcursor loop)
    constexpr float LOOP = 3.F;

    struct Settings {
        float cursorSize   = 24.F;  // logical px, the user's cursor size
        float scale        = 1.F;   // buffer px per logical px
        float glyphScale   = 1.25F; // glyph size relative to the cursor size
        float fx           = 1.F;   // strength of the live effects (0 = none)
        float flicker      = 1.F;   // flame flicker and sway at rest (0 .. 2)
        float motion       = 1.F;   // how strongly motion stretches the flame (0 = never)
        bool  clickEffects = true;  // squash, flame rings, sparks on clicks; hold heat; release flare
        bool  particles    = true;  // live sparks (bursts, shedding, gathering)
        bool  tongues      = true;  // flame tongues streaming off the glyph
        bool  ambient      = true;  // embers rising off the tongue tips at rest

        bool  operator==(const Settings&) const = default;
    };

    struct FrameInput {
        float              dt    = 1.F / 60.F;
        V2                 moved = {}; // logical px the pointer moved since the previous step
        Shape              shape = Shape::ARROW;
        std::vector<Event> events;
    };

    struct Col {
        float r = 1.F, g = 1.F, b = 1.F;
    };

    class Engine {
      public:
        explicit Engine(const Settings& s = {});

        void        configure(const Settings& s);
        void        step(const FrameInput& in);
        // premultiplied ARGB8888 (little endian: B G R A bytes), pixelSize() square
        void        render(uint8_t* bgra, int strideBytes);

        int         pixelSize() const {
            return m_P;
        }
        float logicalSize() const {
            return m_L;
        }
        // hotspot in logical px from the canvas' top-left corner (depends on the shape)
        V2          hotspot() const;
        float       desiredFps(float maxFps) const;
        std::string debug() const;

      private:
        struct Spark {
            V2    p, v;            // u, glyph space (origin = hotspot), u/s
            float r     = 0.6F;    // u
            float age   = 0.F, life = 0.6F;
            float heat  = 0.2F;    // start heat; it cools as it ages
            float buoy  = 1.F;     // how strongly it rises
            bool  world  = true;   // stays where it is on screen while the cursor moves
            bool  gather = false;  // pulled into the core (hold)
            bool  streak = false;  // drawn as a streak along its velocity
            float delay  = 0.F;
        };
        struct Ring {
            V2    c;
            float age = 0.F, life = 0.4F, r0 = 0.5F, r1 = 6.F, w0 = 0.8F, delay = 0.F;
            float heat  = 0.3F;
            float seed  = 0.F;
            bool  world = true;
        };
        // one tapered piece of a flame tongue (or a spinner petal), glyph space
        struct Seg {
            V2    a, b;
            float ra = 1.F, rb = 1.F, ha = 0.5F, hb = 0.9F;
            float x0 = 0.F, y0 = 0.F, x1 = 0.F, y1 = 0.F; // bounds incl. radius
        };
        // a deterministic ember (part of the idle loop)
        struct Ember {
            V2    p;
            float r = 0.5F, heat = 0.5F, a = 1.F;
        };

        void  allocate();
        bool  arrowClass(Shape s) const;
        V2    originPx() const; // the hotspot, buffer px (glyph space origin)
        float upx() const;      // buffer px per u

        // the field, glyph space (u); h receives the heat (0 white-hot .. 1 deep magenta)
        V2    deform(V2 p) const;
        float geom(Shape s, V2 q, float& h) const;
        float body(Shape s, const std::vector<Seg>& segs, V2 q, float& h) const;
        float field(V2 p, float& h) const;
        float ink(Shape s, V2 q) const;
        float flames(V2 q) const;
        float wave(V2 q) const;

        void  build(Shape s, std::vector<Seg>& segs, std::vector<Ember>* embers);
        void  burst(V2 at, int n, float speed, float heat, bool up, bool streak);
        void  onEvent(const Event& e);
        float rnd(float a, float b);
        V2    core() const;

        Settings           m_set;

        // canvas
        int                m_P = 32;
        float              m_L = 32.F;
        float              m_U = 1.25F; // logical px per glyph unit
        std::vector<float> m_D;         // field, buffer px (signed)
        std::vector<float> m_T;         // heat per pixel

        // state
        Shape              m_shape = Shape::ARROW, m_prev = Shape::ARROW;
        float              m_morph = 1.F;
        double             m_time  = 0.0;
        // idle phases, in cycles (all idle motion is periodic over LOOP)
        float              m_flow = 0.F, m_flick = 0.F, m_breath = 0.F, m_emb = 0.F, m_spin = 0.F, m_pulse = 0.F;
        float              m_hot     = 0.F; // hover 0..1
        int                m_pressed = 0;
        float              m_charge  = 0.F; // hold heat 0..1
        float              m_gatherT = 0.F;
        float              m_flare   = 0.F; // click / release flare, decays
        V2                 m_vel;           // u/s, smoothed
        V2                 m_J, m_JV;       // inertial lag (u) and its velocity
        V2                 m_dir = {1.F, 0.F};
        float              m_stretch = 0.F;
        V2                 m_wind;          // where the tongues are blown (unit or 0)
        float              m_windAmt = 0.F; // 0..1
        V2                 m_gust, m_gustV; // sideways kick of the tongues (scroll, workspaces)
        float              m_sq = 0.F, m_sqV = 0.F;      // press squash spring
        float              m_reveal = 1.F, m_revV = 0.F; // ignite
        float              m_urgent  = 0.F;
        bool               m_submap  = false;
        float              m_submapK = 0.F;
        float              m_shedT   = 0.F;
        bool               m_dragging = false;

        std::vector<Seg>   m_segs, m_segsPrev;
        std::vector<Ember> m_embers;
        std::vector<Spark> m_sparks;
        std::vector<Ring>  m_rings;
        std::mt19937       m_rng{0xF1A3EU};
    };
}
