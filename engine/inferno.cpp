#include "inferno.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>

namespace INF {

    namespace {
        struct NameMap {
            const char* name;
            Shape       shape;
        };
        constexpr NameMap NAMES[] = {
            {"default", Shape::ARROW},
            {"left_ptr", Shape::ARROW},
            {"arrow", Shape::ARROW},
            {"top_left_arrow", Shape::ARROW},
            {"left-arrow", Shape::ARROW},
            {"pointer", Shape::POINTER},
            {"hand", Shape::POINTER},
            {"hand1", Shape::POINTER},
            {"hand2", Shape::POINTER},
            {"pointing_hand", Shape::POINTER},
            {"9d800788f1b08800ae810202380a0822", Shape::POINTER},
            {"e29285e634086352946a0e7090d73106", Shape::POINTER},
            {"text", Shape::TEXT},
            {"xterm", Shape::TEXT},
            {"ibeam", Shape::TEXT},
            {"vertical-text", Shape::VTEXT},
            {"wait", Shape::WAIT},
            {"watch", Shape::WAIT},
            {"clock", Shape::WAIT},
            {"progress", Shape::PROGRESS},
            {"left_ptr_watch", Shape::PROGRESS},
            {"half-busy", Shape::PROGRESS},
            {"08e8e1c95fe2fc01f976f1e063a24ccd", Shape::PROGRESS},
            {"3ecb610c1bf2410f44200f48c40d3599", Shape::PROGRESS},
            {"crosshair", Shape::CROSSHAIR},
            {"cross", Shape::CROSSHAIR},
            {"tcross", Shape::CROSSHAIR},
            {"cross_reverse", Shape::CROSSHAIR},
            {"diamond_cross", Shape::CROSSHAIR},
            {"color-picker", Shape::CROSSHAIR},
            {"move", Shape::MOVE},
            {"all-scroll", Shape::MOVE},
            {"all-resize", Shape::MOVE},
            {"fleur", Shape::MOVE},
            {"size_all", Shape::MOVE},
            {"4498f0e0c1937ffe01fd06f973665830", Shape::MOVE},
            {"9081237383d90e509aa00f00170e968f", Shape::MOVE},
            {"grab", Shape::GRAB},
            {"openhand", Shape::GRAB},
            {"fleur_open", Shape::GRAB},
            {"5aca4d189052212118709018842178c0", Shape::GRAB},
            {"grabbing", Shape::GRABBING},
            {"closedhand", Shape::GRABBING},
            {"dnd-move", Shape::GRABBING},
            {"208530c400c041818281048008011002", Shape::GRABBING},
            {"fcf21c00b30f7e3f83fe0dfd12e71cff", Shape::GRABBING},
            {"not-allowed", Shape::NOT_ALLOWED},
            {"no-drop", Shape::NOT_ALLOWED},
            {"forbidden", Shape::NOT_ALLOWED},
            {"crossed_circle", Shape::NOT_ALLOWED},
            {"circle", Shape::NOT_ALLOWED},
            {"dnd-no-drop", Shape::NOT_ALLOWED},
            {"dnd-none", Shape::NOT_ALLOWED},
            {"03b6e0fcb3499374a867c041f52298f0", Shape::NOT_ALLOWED},
            {"help", Shape::HELP},
            {"question_arrow", Shape::HELP},
            {"left_ptr_help", Shape::HELP},
            {"whats_this", Shape::HELP},
            {"dnd-ask", Shape::HELP},
            {"5c6cd98b3f3ebcb1f9c7f1c204630408", Shape::HELP},
            {"d9ce0ab605698f320427677b458ad60b", Shape::HELP},
            {"context-menu", Shape::CONTEXT_MENU},
            {"copy", Shape::COPY},
            {"dnd-copy", Shape::COPY},
            {"1081e37283d90000800003c07f3ef6bf", Shape::COPY},
            {"6407b0e94181790501fd1e167b474872", Shape::COPY},
            {"alias", Shape::ALIAS},
            {"link", Shape::ALIAS},
            {"dnd-link", Shape::ALIAS},
            {"3085a0e285430894940527032f8b26df", Shape::ALIAS},
            {"640fb0e74195791501fd1ed57b41487f", Shape::ALIAS},
            {"cell", Shape::CELL},
            {"plus", Shape::CELL},
            {"zoom-in", Shape::ZOOM_IN},
            {"zoom-out", Shape::ZOOM_OUT},
            {"ns-resize", Shape::RESIZE_NS},
            {"n-resize", Shape::RESIZE_NS},
            {"s-resize", Shape::RESIZE_NS},
            {"top_side", Shape::RESIZE_NS},
            {"bottom_side", Shape::RESIZE_NS},
            {"sb_v_double_arrow", Shape::RESIZE_NS},
            {"v_double_arrow", Shape::RESIZE_NS},
            {"size_ver", Shape::RESIZE_NS},
            {"double_arrow", Shape::RESIZE_NS},
            {"00008160000006810000408080010102", Shape::RESIZE_NS},
            {"2870a09082c103050810ffdffffe0204", Shape::RESIZE_NS},
            {"ew-resize", Shape::RESIZE_EW},
            {"e-resize", Shape::RESIZE_EW},
            {"w-resize", Shape::RESIZE_EW},
            {"left_side", Shape::RESIZE_EW},
            {"right_side", Shape::RESIZE_EW},
            {"sb_h_double_arrow", Shape::RESIZE_EW},
            {"h_double_arrow", Shape::RESIZE_EW},
            {"size_hor", Shape::RESIZE_EW},
            {"028006030e0e7ebffc7f7070c0600140", Shape::RESIZE_EW},
            {"14fef782d02440884392942c11205230", Shape::RESIZE_EW},
            {"nwse-resize", Shape::RESIZE_NWSE},
            {"nw-resize", Shape::RESIZE_NWSE},
            {"se-resize", Shape::RESIZE_NWSE},
            {"top_left_corner", Shape::RESIZE_NWSE},
            {"bottom_right_corner", Shape::RESIZE_NWSE},
            {"bd_double_arrow", Shape::RESIZE_NWSE},
            {"size_fdiag", Shape::RESIZE_NWSE},
            {"ul_angle", Shape::RESIZE_NWSE},
            {"lr_angle", Shape::RESIZE_NWSE},
            {"c7088f0f3e6c8088236ef8e1e3e70000", Shape::RESIZE_NWSE},
            {"nesw-resize", Shape::RESIZE_NESW},
            {"ne-resize", Shape::RESIZE_NESW},
            {"sw-resize", Shape::RESIZE_NESW},
            {"top_right_corner", Shape::RESIZE_NESW},
            {"bottom_left_corner", Shape::RESIZE_NESW},
            {"fd_double_arrow", Shape::RESIZE_NESW},
            {"size_bdiag", Shape::RESIZE_NESW},
            {"ur_angle", Shape::RESIZE_NESW},
            {"ll_angle", Shape::RESIZE_NESW},
            {"fcf1c3c7cd4491d801f1e1c78f100000", Shape::RESIZE_NESW},
            {"col-resize", Shape::COL_RESIZE},
            {"split_h", Shape::COL_RESIZE},
            {"row-resize", Shape::ROW_RESIZE},
            {"split_v", Shape::ROW_RESIZE},
        };

        constexpr const char* SHAPE_NAMES[] = {"arrow",     "pointer",  "text",        "vtext", "wait",         "progress", "crosshair", "move",
                                               "grab",      "grabbing", "not-allowed", "help",  "context-menu", "copy",     "alias",     "cell",
                                               "zoom-in",   "zoom-out", "ns-resize",   "ew-resize", "nwse-resize", "nesw-resize", "col-resize", "row-resize"};

        constexpr float TAU = 6.28318530718F;
        constexpr float PI  = 3.14159265359F;

        // the flat palette (sRGB), after the concept sheet: white-hot yellow,
        // orange, red, crimson, deep magenta, on a near-black plum
        struct Stop {
            float h;
            Col   c;
        };
        constexpr Stop RAMP[] = {
            {0.00F, {1.00F, 0.97F, 0.78F}}, // white-hot
            {0.13F, {1.00F, 0.83F, 0.16F}}, // yellow
            {0.32F, {1.00F, 0.60F, 0.08F}}, // amber
            {0.50F, {1.00F, 0.40F, 0.10F}}, // orange
            {0.66F, {0.96F, 0.22F, 0.20F}}, // red
            {0.80F, {0.87F, 0.08F, 0.33F}}, // crimson
            {0.92F, {0.66F, 0.05F, 0.29F}}, // raspberry
            {1.00F, {0.47F, 0.03F, 0.23F}}, // deep magenta
        };
        constexpr Col OUTLINE = {0.105F, 0.016F, 0.04F};
        constexpr Col SHADOW  = {0.05F, 0.0F, 0.012F};
        constexpr Col INKC    = {1.00F, 0.95F, 0.80F};
        constexpr Col GLOWC   = {1.00F, 0.45F, 0.08F};
        constexpr Col SUBMAPC = {0.95F, 0.12F, 0.45F};

        // canvas, in glyph units: the hotspot of arrow-like shapes sits BEFORE u
        // from the top-left corner, the others in the middle
        constexpr float CANVAS = 44.F, BEFORE = 11.F;

        Col mix(Col a, Col b, float k) {
            return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k};
        }
        float clamp01(float x) {
            return std::clamp(x, 0.F, 1.F);
        }
        float smooth(float e0, float e1, float x) {
            const float t = clamp01((x - e0) / (e1 - e0));
            return t * t * (3.F - 2.F * t);
        }
        float ease(float t) {
            t = clamp01(t);
            return t * t * (3.F - 2.F * t);
        }
        float easeOut(float t) {
            t = clamp01(t);
            return 1.F - (1.F - t) * (1.F - t) * (1.F - t);
        }
        float fract(float x) {
            return x - std::floor(x);
        }
        float len(V2 a) {
            return std::sqrt(a.x * a.x + a.y * a.y);
        }
        V2 sub(V2 a, V2 b) {
            return {a.x - b.x, a.y - b.y};
        }
        V2 add(V2 a, V2 b) {
            return {a.x + b.x, a.y + b.y};
        }
        V2 mulv(V2 a, float k) {
            return {a.x * k, a.y * k};
        }
        float dot(V2 a, V2 b) {
            return a.x * b.x + a.y * b.y;
        }
        V2 norm(V2 a) {
            const float l = len(a);
            return l > 1e-6F ? V2{a.x / l, a.y / l} : V2{0.F, -1.F};
        }
        V2 perp(V2 a) {
            return {-a.y, a.x};
        }
        // q rotated by -a: evaluates a shape rotated by +a
        V2 rot(V2 q, float a) {
            const float c = std::cos(a), s = std::sin(a);
            return {c * q.x + s * q.y, -s * q.x + c * q.y};
        }

        Col ramp(float h) {
            h = clamp01(h);
            for (size_t i = 1; i < std::size(RAMP); ++i)
                if (h <= RAMP[i].h) {
                    const float k = (h - RAMP[i - 1].h) / (RAMP[i].h - RAMP[i - 1].h);
                    return mix(RAMP[i - 1].c, RAMP[i].c, k);
                }
            return RAMP[std::size(RAMP) - 1].c;
        }

        // polynomial smooth minimum, carrying heat along
        float smin(float a, float b, float k) {
            const float h = std::max(k - std::abs(a - b), 0.F) / k;
            return std::min(a, b) - h * h * k * 0.25F;
        }
        float sminH(float a, float ha, float b, float hb, float k, float& h) {
            const float w = clamp01(0.5F + 0.5F * (b - a) / k); // 1: a wins
            h             = hb + (ha - hb) * w;
            return smin(a, b, k);
        }

        float circle(V2 q, V2 c, float r) {
            return len(sub(q, c)) - r;
        }
        float capsule(V2 q, V2 a, V2 b, float r) {
            const V2    pa = sub(q, a), ba = sub(b, a);
            const float h  = clamp01(dot(pa, ba) / std::max(1e-6F, dot(ba, ba)));
            return len({pa.x - ba.x * h, pa.y - ba.y * h}) - r;
        }
        float roundBox(V2 q, V2 c, V2 half, float r) {
            const float qx = std::abs(q.x - c.x) - half.x + r, qy = std::abs(q.y - c.y) - half.y + r;
            return len({std::max(qx, 0.F), std::max(qy, 0.F)}) + std::min(std::max(qx, qy), 0.F) - r;
        }
        float ring(V2 q, V2 c, float R, float w) {
            return std::abs(len(sub(q, c)) - R) - w;
        }
        template <size_t N>
        float poly(V2 p, const V2 (&v)[N]) {
            float d = dot(sub(p, v[0]), sub(p, v[0]));
            float s = 1.F;
            for (size_t i = 0, j = N - 1; i < N; j = i, ++i) {
                const V2    e = sub(v[j], v[i]), w = sub(p, v[i]);
                const float h = clamp01(dot(w, e) / dot(e, e));
                const V2    b = {w.x - e.x * h, w.y - e.y * h};
                d             = std::min(d, dot(b, b));
                const bool c1 = p.y >= v[i].y, c2 = p.y < v[j].y, c3 = e.x * w.y > e.y * w.x;
                if ((c1 && c2 && c3) || (!c1 && !c2 && !c3))
                    s = -s;
            }
            return s * std::sqrt(d);
        }
        // a cone: radius r1 at the origin, r2 at (0, h)
        float unevenCapsule(V2 p, float r1, float r2, float h) {
            if (h <= std::abs(r1 - r2) + 1e-3F)
                return std::min(len(p) - r1, len({p.x, p.y - h}) - r2);
            p.x           = std::abs(p.x);
            const float b = (r1 - r2) / h;
            const float a = std::sqrt(1.F - b * b);
            const float k = p.x * -b + p.y * a;
            if (k < 0.F)
                return len(p) - r1;
            if (k > a * h)
                return len({p.x, p.y - h}) - r2;
            return p.x * a + p.y * b - r1;
        }
        // the same cone from a (radius ra) to b (radius rb); t: where along it q is
        float taper(V2 q, V2 a, V2 b, float ra, float rb, float& t) {
            const V2    ba = sub(b, a);
            const float h  = len(ba);
            const V2    pa = sub(q, a);
            if (h < 1e-4F) {
                t = 0.F;
                return len(pa) - ra;
            }
            const V2 n = {ba.x / h, ba.y / h};
            const V2 l = {pa.x * n.y - pa.y * n.x, dot(pa, n)};
            t          = clamp01(l.y / h);
            return unevenCapsule(l, ra, rb, h);
        }
        // a flat diamond (a square standing on its corner), half-diagonal r
        float diamond(V2 q, V2 c, float r) {
            return (std::abs(q.x - c.x) + std::abs(q.y - c.y) - r) * 0.70710678F;
        }

        // ---------------------------------------------------------------
        // glyphs (u; origin = hotspot; y down; ~25 u tall)

        // the dart of the concept: a long left edge, a point on the right and a
        // notch in between, where the flames stream out
        constexpr V2 ARROW_P[] = {{0.8F, 0.8F}, {1.9F, 20.2F}, {6.8F, 15.6F}, {15.8F, 14.6F}};
        float arrow(V2 q) {
            return poly(q, ARROW_P) - 0.75F;
        }

        // two-headed arrow along x, tips at +-half: diamond-ish flame heads
        float dblArrow(V2 q, float half, float push = 0.F) {
            half += push;
            const float shaft = capsule(q, {-half + 4.4F, 0.F}, {half - 4.4F, 0.F}, 1.15F);
            const V2    a     = {std::abs(q.x), q.y};
            const V2    TRI[] = {{half - 0.6F, 0.F}, {half - 5.0F, 3.2F}, {half - 3.9F, 0.F}, {half - 5.0F, -3.2F}};
            return smin(shaft, poly(a, TRI) - 0.55F, 0.8F);
        }

        float handPointer(V2 q) {
            float f = capsule(q, {0.F, 2.6F}, {0.F, 11.5F}, 2.3F);
            f       = std::min(f, capsule(q, {4.9F, 8.4F}, {4.9F, 13.0F}, 2.15F));
            f       = std::min(f, capsule(q, {9.0F, 9.6F}, {9.0F, 13.5F}, 2.0F));
            f       = std::min(f, capsule(q, {12.6F, 11.0F}, {12.6F, 14.6F}, 1.8F));
            const float palm  = roundBox(q, {5.6F, 17.0F}, {8.0F, 5.4F}, 4.2F);
            const float thumb = capsule(q, {-2.0F, 16.6F}, {-5.6F, 12.0F}, 2.2F);
            return smin(smin(f, palm, 1.3F), thumb, 1.2F);
        }

        float openHand(V2 q) {
            float f = capsule(q, {-3.0F, -2.0F}, {-3.9F, -9.2F}, 1.75F);
            f       = std::min(f, capsule(q, {0.4F, -2.0F}, {0.4F, -10.5F}, 1.8F));
            f       = std::min(f, capsule(q, {3.8F, -2.0F}, {4.6F, -9.4F}, 1.75F));
            f       = std::min(f, capsule(q, {6.3F, 0.0F}, {8.0F, -6.2F}, 1.55F));
            const float palm  = roundBox(q, {0.7F, 2.6F}, {5.4F, 4.4F}, 3.2F);
            const float thumb = capsule(q, {-4.4F, 3.6F}, {-9.0F, -0.6F}, 1.8F);
            return smin(smin(f, palm, 1.2F), thumb, 1.0F);
        }

        float fist(V2 q) {
            float k = circle(q, {-3.9F, -2.6F}, 1.95F);
            k       = std::min(k, circle(q, {-0.5F, -3.3F}, 2.0F));
            k       = std::min(k, circle(q, {2.9F, -3.1F}, 1.95F));
            k       = std::min(k, circle(q, {5.9F, -2.0F}, 1.75F));
            const float palm  = roundBox(q, {0.6F, 1.8F}, {6.0F, 4.3F}, 3.3F);
            const float thumb = capsule(q, {-6.4F, 2.0F}, {-1.2F, -0.2F}, 1.6F);
            return smin(smin(k, palm, 1.1F), thumb, 0.7F);
        }

        // the I-beam of the concept: a stem with flared wedge serifs
        float ibeam(V2 q) {
            const float stem = capsule(q, {0.F, -7.6F}, {0.F, 7.6F}, 1.05F);
            const V2    a    = {std::abs(q.x), std::abs(q.y)};
            const V2    SER[] = {{0.F, 9.9F}, {0.F, 7.0F}, {1.2F, 7.6F}, {4.0F, 9.9F}};
            return smin(stem, poly(a, SER) - 0.45F, 1.0F);
        }

        // ---------------------------------------------------------------
        // per-shape data: heat gradient, flame emitters, spinner petals

        struct Emit {
            V2    base, dir;
            float len = 4.F, w = 1.F, ph = 0.F;
            float curl = 0.F; // how far the tongue bends along its length (radians, + = towards +x when pointing down)
        };
        struct Info {
            bool              arrowClass = false;
            V2                core;
            // heat: h0 at ga rising to h1 at gb (or radially, out to R)
            V2                ga = {0.F, -10.F}, gb = {0.F, 10.F};
            float             h0 = 0.14F, h1 = 0.78F;
            bool              radial = false;
            float             R      = 11.F;
            std::vector<Emit> emit;
            bool              ink    = false;
            int               petals = 0;
            V2                ringC;
            float             ringR = 0.F, petalW = 0.F;
        };

        // the comet tail of the concept: swooping tongues off the notch, bending right
        const std::vector<Emit> ARROW_E = {
            {{3.2F, 16.6F}, {0.30F, 0.95F}, 12.5F, 2.7F, 0.0F, 0.75F},
            {{8.2F, 15.0F}, {0.55F, 0.83F}, 10.0F, 2.35F, 0.37F, 0.7F},
            {{12.8F, 14.6F}, {0.80F, 0.60F}, 5.8F, 1.55F, 0.71F, 0.5F},
            {{2.0F, 18.8F}, {0.05F, 1.0F}, 6.0F, 1.35F, 0.55F, 0.6F},
        };
        const std::vector<Emit> SMALL_ARROW_E = {
            {{3.2F, 16.6F}, {0.25F, 0.97F}, 8.0F, 2.5F, 0.0F, 0.6F},
            {{8.2F, 15.0F}, {0.45F, 0.89F}, 4.6F, 1.8F, 0.37F, 0.5F},
            {{2.0F, 18.8F}, {0.05F, 1.0F}, 4.5F, 1.25F, 0.55F, 0.5F},
        };

        const Info& info(Shape s) {
            static const std::vector<Info> TABLE = [] {
                std::vector<Info> t(static_cast<size_t>(Shape::COUNT));
                auto set = [&](Shape s, Info i) { t[static_cast<size_t>(s)] = std::move(i); };
                const Info ARROW_I = {.arrowClass = true, .core = {6.0F, 11.0F}, .ga = {0.8F, 0.8F}, .gb = {10.F, 21.F}, .h0 = 0.10F, .h1 = 0.78F, .emit = ARROW_E};
                set(Shape::ARROW, ARROW_I);
                set(Shape::POINTER,
                    {.arrowClass = true,
                     .core       = {5.0F, 15.5F},
                     .ga         = {0.F, 0.F},
                     .gb         = {10.F, 23.F},
                     .h0         = 0.10F,
                     .h1         = 0.72F,
                     .emit = {{{9.4F, 21.0F}, {0.4F, 0.92F}, 9.0F, 2.6F, 0.1F, 0.7F}, {{3.6F, 21.4F}, {0.12F, 0.99F}, 6.5F, 2.2F, 0.5F, 0.6F}, {{13.0F, 17.6F}, {0.8F, 0.6F}, 5.0F, 1.7F, 0.8F, 0.5F}}});
                set(Shape::TEXT,
                    {.ga = {0.F, -10.F}, .gb = {0.F, 10.F}, .h0 = 0.12F, .h1 = 0.8F, .emit = {{{-3.4F, -9.3F}, {-0.3F, -0.95F}, 3.0F, 0.9F, 0.2F}, {{3.4F, -9.3F}, {0.3F, -0.95F}, 3.5F, 0.9F, 0.65F}}});
                set(Shape::VTEXT,
                    {.ga = {-10.F, 0.F}, .gb = {10.F, 0.F}, .h0 = 0.12F, .h1 = 0.8F, .emit = {{{-9.3F, -3.4F}, {-0.35F, -0.94F}, 3.0F, 0.9F, 0.2F}, {{9.3F, -3.4F}, {0.35F, -0.94F}, 3.4F, 0.9F, 0.65F}}});
                set(Shape::WAIT, {.radial = true, .R = 8.F, .petals = 8, .ringC = {0.F, 0.F}, .ringR = 8.2F, .petalW = 2.15F});
                Info progress   = ARROW_I;
                progress.emit   = SMALL_ARROW_E;
                progress.petals = 6;
                progress.ringC  = {18.2F, 21.6F};
                progress.ringR  = 3.6F;
                progress.petalW = 1.05F;
                set(Shape::PROGRESS, progress);
                set(Shape::CROSSHAIR, {.h0 = 0.08F, .h1 = 0.72F, .radial = true, .R = 12.F});
                set(Shape::MOVE, {.h0 = 0.08F, .h1 = 0.66F, .radial = true, .R = 12.5F});
                set(Shape::GRAB,
                    {.core = {0.7F, 2.6F},
                     .ga   = {-2.F, -10.F},
                     .gb   = {3.F, 7.F},
                     .h0   = 0.12F,
                     .h1   = 0.74F,
                     .emit = {{{-1.4F, 6.2F}, {0.1F, 0.99F}, 5.6F, 2.1F, 0.15F, 0.6F}, {{3.8F, 6.0F}, {0.4F, 0.92F}, 6.6F, 2.0F, 0.6F, 0.6F}}});
                set(Shape::GRABBING,
                    {.core = {0.6F, 1.8F},
                     .ga   = {-2.F, -6.F},
                     .gb   = {3.F, 6.F},
                     .h0   = 0.12F,
                     .h1   = 0.74F,
                     .emit = {{{-1.8F, 5.4F}, {0.1F, 0.99F}, 5.8F, 2.1F, 0.3F, 0.6F}, {{3.6F, 5.4F}, {0.4F, 0.92F}, 6.8F, 2.0F, 0.78F, 0.6F}}});
                set(Shape::NOT_ALLOWED,
                    {.ga   = {-6.F, -7.F},
                     .gb   = {6.F, 7.F},
                     .h0   = 0.2F,
                     .h1   = 0.86F,
                     .emit = {{{-3.6F, -6.4F}, {-0.3F, -0.95F}, 3.0F, 1.0F, 0.25F}, {{3.6F, -6.4F}, {0.3F, -0.95F}, 3.4F, 1.0F, 0.7F}, {{0.F, -7.4F}, {0.F, -1.F}, 2.6F, 0.85F, 0.45F}}});
                Info help = ARROW_I;
                help.emit = SMALL_ARROW_E;
                help.ink  = true;
                set(Shape::HELP, help);
                set(Shape::CONTEXT_MENU, help);
                set(Shape::COPY, help);
                set(Shape::ALIAS, help);
                set(Shape::CELL, {.ga = {-7.F, -7.F}, .gb = {7.F, 7.F}, .h0 = 0.12F, .h1 = 0.74F, .emit = {{{0.F, -8.4F}, {0.F, -1.F}, 2.8F, 1.25F, 0.3F}}});
                set(Shape::ZOOM_IN, {.ga = {-6.F, -6.F}, .gb = {10.F, 10.F}, .h0 = 0.12F, .h1 = 0.78F, .emit = {{{-2.6F, -5.9F}, {-0.2F, -0.98F}, 2.8F, 0.95F, 0.4F}}});
                set(Shape::ZOOM_OUT, t[static_cast<size_t>(Shape::ZOOM_IN)]);
                set(Shape::RESIZE_NS, {.ga = {0.F, -11.F}, .gb = {0.F, 11.F}, .h0 = 0.14F, .h1 = 0.68F});
                set(Shape::RESIZE_EW, {.ga = {-11.F, 0.F}, .gb = {11.F, 0.F}, .h0 = 0.14F, .h1 = 0.68F});
                set(Shape::RESIZE_NWSE, {.ga = {-8.F, -8.F}, .gb = {8.F, 8.F}, .h0 = 0.14F, .h1 = 0.68F});
                set(Shape::RESIZE_NESW, {.ga = {8.F, -8.F}, .gb = {-8.F, 8.F}, .h0 = 0.14F, .h1 = 0.68F});
                set(Shape::COL_RESIZE, {.ga = {-11.F, 0.F}, .gb = {11.F, 0.F}, .h0 = 0.14F, .h1 = 0.68F});
                set(Shape::ROW_RESIZE, {.ga = {0.F, -11.F}, .gb = {0.F, 11.F}, .h0 = 0.14F, .h1 = 0.68F});
                return t;
            }();
            return TABLE[std::min(static_cast<size_t>(s), TABLE.size() - 1)];
        }

        float gradHeat(const Info& I, V2 q) {
            if (I.radial)
                return I.h0 + (I.h1 - I.h0) * clamp01(len(q) / I.R);
            const V2 ab = sub(I.gb, I.ga);
            return I.h0 + (I.h1 - I.h0) * clamp01(dot(sub(q, I.ga), ab) / std::max(1e-4F, dot(ab, ab)));
        }

        bool hoverShape(Shape s) {
            return s == Shape::POINTER || s == Shape::GRAB || s == Shape::GRABBING;
        }
    }

    std::optional<Shape> shapeFromName(std::string_view name) {
        for (auto const& n : NAMES)
            if (name == n.name)
                return n.shape;
        return std::nullopt;
    }

    const char* shapeName(Shape s) {
        return s < Shape::COUNT ? SHAPE_NAMES[static_cast<int>(s)] : "?";
    }

    std::vector<std::pair<std::string, Shape>> allShapeNames() {
        std::vector<std::pair<std::string, Shape>> out;
        for (auto const& n : NAMES)
            out.emplace_back(n.name, n.shape);
        return out;
    }

    // ----------------------------------------------------------------------
    // canvas

    Engine::Engine(const Settings& s) : m_set(s) {
        allocate();
        build(m_shape, m_segs, &m_embers);
    }

    void Engine::configure(const Settings& s) {
        const bool REALLOC = s.cursorSize != m_set.cursorSize || s.scale != m_set.scale || s.glyphScale != m_set.glyphScale;
        m_set              = s;
        if (REALLOC)
            allocate();
    }

    void Engine::allocate() {
        float       size  = std::clamp(m_set.cursorSize, 8.F, 256.F);
        const float scale = std::clamp(m_set.scale, 0.5F, 4.F);
        const float GS    = std::clamp(m_set.glyphScale, 0.5F, 3.F);
        for (int pass = 0; pass < 8; ++pass) {
            m_U = size / 24.F * GS;
            m_L = CANVAS * m_U;
            if (m_L * scale <= 256.F)
                break;
            size *= 256.F / (m_L * scale) * 0.98F; // the hardware cursor plane tops out at 256 px
        }
        m_P = std::max(8, static_cast<int>(std::ceil(m_L * scale)));
        m_L = static_cast<float>(m_P) / scale;
        m_D.assign(static_cast<size_t>(m_P) * m_P, 1e3F);
        m_T.assign(static_cast<size_t>(m_P) * m_P, 0.5F);
    }

    bool Engine::arrowClass(Shape s) const {
        return info(s).arrowClass;
    }

    float Engine::upx() const {
        return m_U * std::clamp(m_set.scale, 0.5F, 4.F);
    }

    V2 Engine::originPx() const {
        if (arrowClass(m_shape)) {
            const float H = std::round(BEFORE * upx());
            return {H, H};
        }
        const float C = std::round(m_P * 0.5F);
        return {C, C};
    }

    V2 Engine::hotspot() const {
        const float S = std::clamp(m_set.scale, 0.5F, 4.F);
        const V2    O = originPx();
        return {O.x / S, O.y / S};
    }

    V2 Engine::core() const {
        return info(m_shape).core;
    }

    // ----------------------------------------------------------------------
    // flame tongues, spinner petals and idle embers, rebuilt every step

    void Engine::build(Shape s, std::vector<Seg>& segs, std::vector<Ember>* embers) {
        segs.clear();
        if (embers)
            embers->clear();
        const Info& I   = info(s);
        const float FL  = std::clamp(m_set.flicker, 0.F, 2.F);
        const float MOT = std::clamp(m_set.motion, 0.F, 3.F);

        // where a tongue tip may reach: inside the canvas, with room for the
        // stretch and the lag the deformation adds
        const float LO  = I.arrowClass ? -BEFORE + 1.5F : -CANVAS * 0.5F + 1.5F;
        const float HI  = I.arrowClass ? CANVAS - BEFORE - 1.5F : CANVAS * 0.5F - 1.5F;
        const float SHR = 1.F / (1.F + m_stretch);
        const float JL  = len(m_J);
        const float lo  = LO * SHR + JL, hi = HI * SHR - JL;

        auto addSeg = [&](V2 a, V2 b, float ra, float rb, float ha, float hb) {
            const float R = std::max(ra, rb) + 0.6F;
            segs.push_back({a, b, ra, rb, ha, hb, std::min(a.x, b.x) - R, std::min(a.y, b.y) - R, std::max(a.x, b.x) + R, std::max(a.y, b.y) + R});
        };

        if (m_set.tongues) {
            const V2 GUST = m_gust;
            for (size_t j = 0; j < I.emit.size(); ++j) {
                const Emit& e   = I.emit[j];
                const V2    r   = norm(e.dir);
                const float ph  = e.ph;
                const float flk = 1.F + FL * (0.15F * std::sin(TAU * (3.F * m_flick + ph)) + 0.08F * std::sin(TAU * (5.F * m_flick + 2.F * ph + 0.3F)));
                const float wa  = clamp01(m_windAmt * MOT);
                float       L   = e.len * flk * (1.F + 0.9F * wa + 0.55F * m_charge + 0.25F * m_hot + 0.55F * m_flare);
                const float hb  = gradHeat(I, e.base) - 0.06F;

                constexpr int N = 5;
                V2            pts[N];
                V2            dirs[N];
                auto          path = [&](float Ln) {
                    pts[0] = e.base;
                    for (int i = 0; i < N; ++i) {
                        const float t = static_cast<float>(i) / (N - 1);
                        const float a = clamp01(wa * (0.35F + 0.9F * t));
                        // the rest direction bends along the tongue (the swoosh); the
                        // wind straightens it out
                        const V2 rc = rot(r, e.curl * t * (1.F - 0.7F * a));
                        dirs[i]       = norm(add(mulv(rc, 1.F - a), mulv(m_wind, a)));
                        if (i > 0) {
                            const V2 md = norm(add(dirs[i - 1], dirs[i]));
                            pts[i]      = add(pts[i - 1], mulv(md, Ln / (N - 1)));
                        }
                    }
                };
                path(L);
                // keep the tip (and the whole path) on the canvas
                float f = 1.F;
                for (int i = 1; i < N; ++i) {
                    const V2 d = sub(pts[i], e.base);
                    if (pts[i].x > hi && d.x > 1e-3F)
                        f = std::min(f, (hi - e.base.x) / d.x);
                    if (pts[i].x < lo && d.x < -1e-3F)
                        f = std::min(f, (lo - e.base.x) / d.x);
                    if (pts[i].y > hi && d.y > 1e-3F)
                        f = std::min(f, (hi - e.base.y) / d.y);
                    if (pts[i].y < lo && d.y < -1e-3F)
                        f = std::min(f, (lo - e.base.y) / d.y);
                }
                if (f < 1.F) {
                    L *= std::max(0.2F, f);
                    path(L);
                }

                V2    P[N];
                float RAD[N], H[N];
                for (int i = 0; i < N; ++i) {
                    const float t  = static_cast<float>(i) / (N - 1);
                    // a wave runs out along the tongue: the flicker
                    const float sw = 0.13F * L * FL * std::pow(t, 1.2F) * std::sin(TAU * (2.F * m_flick + ph) - 3.1F * t) * (1.F - 0.6F * wa);
                    const V2    pp = perp(dirs[i]);
                    P[i]           = add(pts[i], add(mulv(pp, sw), mulv(GUST, t * t * L * 0.25F)));
                    RAD[i]         = e.w * (1.F - 0.94F * std::pow(t, 0.75F)) * (1.F + 0.15F * m_charge + 0.1F * m_flare) + 0.04F;
                    H[i]           = std::clamp(hb + (1.0F - hb) * std::pow(t, 0.65F) - 0.22F * m_flare - 0.2F * m_charge, 0.F, 1.F);
                }
                for (int i = 0; i + 1 < N; ++i)
                    addSeg(P[i], P[i + 1], RAD[i], RAD[i + 1], H[i], H[i + 1]);

                // embers rise off the tip, two per tongue, staggered
                if (embers && m_set.ambient) {
                    const V2    tip   = P[N - 1];
                    const V2    drift = norm(add(dirs[N - 1], {0.F, -1.3F}));
                    const float vis   = (1.F - wa) * (1.F - 0.6F * m_charge);
                    for (int k = 0; k < 2 && vis > 0.02F; ++k) {
                        const float e1 = fract(m_emb + static_cast<float>(j) * 0.37F + 0.5F * k);
                        const V2    side = perp(drift);
                        const float wig  = 0.9F * std::sin(TAU * (e1 * 1.5F + 0.3F * static_cast<float>(j) + 0.5F * k));
                        const V2    p    = add(tip, add(mulv(drift, 0.6F + 7.0F * e1), mulv(side, wig * e1)));
                        if (p.x < lo || p.x > hi || p.y < lo || p.y > hi)
                            continue;
                        const float a = smooth(0.F, 0.12F, e1) * (1.F - smooth(0.7F, 1.F, e1)) * vis;
                        embers->push_back({p, (0.62F - 0.3F * e1) * std::min(1.F, e.w), 0.25F + 0.65F * e1, a});
                    }
                }
            }
        }

        // a ring of flame petals (wait / progress): each a comma with a hot head
        // and a cooler tail; the ring turns twice per loop and a swell runs round it
        if (I.petals > 0) {
            const int N = I.petals;
            for (int i = 0; i < N; ++i) {
                const float fi  = static_cast<float>(i) / N;
                const float th0 = TAU * (fi + m_spin);
                const float sw  = 0.78F + 0.38F * std::pow(0.5F + 0.5F * std::cos(TAU * (fi - m_pulse)), 3.F);
                const float hh  = 0.06F + 0.86F * static_cast<float>(N - 1 - i) / (N - 1);
                constexpr int M = 4;
                V2            P[M + 1];
                float         RAD[M + 1], H[M + 1];
                for (int k = 0; k <= M; ++k) {
                    const float t  = static_cast<float>(k) / M;
                    const float th = th0 - (0.48F + 0.06F * sw) * t;
                    const float rr = I.ringR * (1.F - 0.12F * t * t);
                    P[k]           = {I.ringC.x + rr * std::cos(th), I.ringC.y + rr * std::sin(th)};
                    RAD[k]         = I.petalW * sw * (1.F - 0.88F * std::pow(t, 0.8F)) + 0.05F;
                    H[k]           = std::clamp(hh + 0.12F * t - 0.25F * m_charge, 0.F, 1.F);
                }
                for (int k = 0; k < M; ++k)
                    addSeg(P[k], P[k + 1], RAD[k], RAD[k + 1], H[k], H[k + 1]);
            }
        }
    }

    // ----------------------------------------------------------------------
    // the field

    V2 Engine::deform(V2 p) const {
        // visual = reveal(squash(stretch(lag(src)))): undo them outside-in.
        // Every step is anchored at the origin, the hotspot.
        V2          q = p;
        const float R = arrowClass(m_shape) ? 17.F : 11.F;
        const float w = smooth(0.F, R, len(q));
        q             = {q.x - m_J.x * w, q.y - m_J.y * w};

        if (m_stretch > 0.002F) {
            const float s = 1.F + m_stretch;
            const V2    n = m_dir;
            const float a = dot(q, n) / s;
            const float b = (n.x * q.y - n.y * q.x) * std::sqrt(s);
            q             = {n.x * a - n.y * b, n.y * a + n.x * b};
        }

        const float sq = std::clamp(m_sq, -1.2F, 1.6F);
        const float sx = std::clamp(1.F + 0.09F * sq, 0.8F, 1.25F);
        const float sy = std::clamp(1.F - 0.15F * sq, 0.72F, 1.25F);
        q              = {q.x / sx, q.y / sy};

        const float rv = std::max(0.04F, m_reveal);
        return {q.x / rv, q.y / rv};
    }

    float Engine::geom(Shape s, V2 q, float& h) const {
        const Info& I = info(s);
        h             = gradHeat(I, q);
        // resize heads breathe outwards and back
        const float PUSH = 0.8F * std::sin(TAU * 2.F * m_flick) * std::clamp(m_set.flicker, 0.F, 2.F);
        switch (s) {
            case Shape::ARROW: return arrow(q);
            case Shape::POINTER: {
                float d = handPointer(q);
                // the spark marks of the concept, pulsing while hovering
                if (m_hot > 0.02F) {
                    const float PULSE = 0.5F + 0.5F * std::sin(TAU * 2.F * m_breath);
                    const float L     = m_hot * (1.1F + 0.8F * PULSE);
                    const float ANG[] = {-2.6F, -2.05F, -1.5F, -0.95F};
                    for (int i = 0; i < 4; ++i) {
                        const V2    n  = {std::cos(ANG[i]), std::sin(ANG[i])};
                        const float r0 = 4.2F + 0.35F * PULSE;
                        const V2    a = {n.x * r0, 2.6F + n.y * r0}, b = {n.x * (r0 + L), 2.6F + n.y * (r0 + L)};
                        const float c = capsule(q, a, b, 0.55F * m_hot);
                        d             = sminH(d, h, c, 0.3F, 0.01F, h);
                    }
                }
                return d;
            }
            case Shape::TEXT: return ibeam(q);
            case Shape::VTEXT: return ibeam({q.y, q.x});
            case Shape::WAIT: return 1e3F;
            case Shape::PROGRESS: return arrow(q);
            case Shape::CROSSHAIR: {
                // four flame diamonds round a small diamond, each arm breathing
                float d = diamond(q, {}, 1.7F);
                for (int i = 0; i < 4; ++i) {
                    const V2    r   = rot(q, i * TAU / 4.F);
                    const float tip = 11.4F + 0.7F * std::sin(TAU * (2.F * m_flick + 0.25F * i));
                    const V2    SP[] = {{3.2F, 0.F}, {6.4F, 1.9F}, {tip, 0.F}, {6.4F, -1.9F}};
                    d                = std::min(d, poly(r, SP) - 0.3F);
                }
                return d;
            }
            case Shape::MOVE: {
                float d = diamond(q, {}, 3.0F) - 0.3F;
                for (int i = 0; i < 4; ++i) {
                    const V2    r     = rot(q, i * TAU / 4.F);
                    const float push  = 0.45F * std::sin(TAU * (2.F * m_flick + 0.25F * i));
                    const float shaft = capsule(r, {0.F, 0.F}, {8.4F + push, 0.F}, 1.15F);
                    const V2    TRI[] = {{12.6F + push, 0.F}, {7.6F + push, 3.4F}, {8.8F + push, 0.F}, {7.6F + push, -3.4F}};
                    d                 = smin(d, smin(shaft, poly(r, TRI) - 0.5F, 0.8F), 0.9F);
                }
                return d;
            }
            case Shape::GRAB: return openHand(q);
            case Shape::GRABBING: return fist(q);
            case Shape::NOT_ALLOWED: return smin(ring(q, {}, 7.4F, 1.35F), capsule(q, {-5.1F, -5.1F}, {5.1F, 5.1F}, 1.25F), 0.8F);
            case Shape::HELP:
            case Shape::COPY:
            case Shape::ALIAS: {
                const float a = arrow(q);
                const float b = circle(q, {17.6F, 21.6F}, 4.3F);
                return sminH(a, h, b, 0.84F, 0.9F, h);
            }
            case Shape::CONTEXT_MENU: {
                const float a = arrow(q);
                const float b = roundBox(q, {18.0F, 21.6F}, {3.8F, 4.1F}, 1.4F);
                return sminH(a, h, b, 0.84F, 0.9F, h);
            }
            case Shape::CELL: return smin(capsule(q, {-7.0F, 0.F}, {7.0F, 0.F}, 2.1F), capsule(q, {0.F, -7.0F}, {0.F, 7.0F}, 2.1F), 1.4F);
            case Shape::ZOOM_IN:
            case Shape::ZOOM_OUT: {
                float       d    = ring(q, {}, 5.3F, 1.15F);
                const float hand = capsule(q, {4.6F, 4.6F}, {9.6F, 9.6F}, 1.75F);
                d                = smin(d, hand, 1.2F);
                float       hl   = 0.2F;
                float       g    = capsule(q, {-2.4F, 0.F}, {2.4F, 0.F}, 0.75F);
                if (s == Shape::ZOOM_IN)
                    g = std::min(g, capsule(q, {0.F, -2.4F}, {0.F, 2.4F}, 0.75F));
                return sminH(d, h, g, hl, 0.01F, h);
            }
            case Shape::RESIZE_EW: return dblArrow(q, 11.6F, PUSH);
            case Shape::RESIZE_NS: return dblArrow(rot(q, TAU / 4.F), 11.6F, PUSH);
            case Shape::RESIZE_NWSE: return dblArrow(rot(q, TAU / 8.F), 10.8F, PUSH);
            case Shape::RESIZE_NESW: return dblArrow(rot(q, -TAU / 8.F), 10.8F, PUSH);
            case Shape::COL_RESIZE: return smin(dblArrow(q, 11.6F, PUSH), capsule(q, {0.F, -6.6F}, {0.F, 6.6F}, 1.05F), 1.0F);
            case Shape::ROW_RESIZE: {
                const V2 r = rot(q, TAU / 4.F);
                return smin(dblArrow(r, 11.6F, PUSH), capsule(r, {0.F, -6.6F}, {0.F, 6.6F}, 1.05F), 1.0F);
            }
            default: return arrow(q);
        }
    }

    float Engine::body(Shape s, const std::vector<Seg>& segs, V2 q, float& h) const {
        float d = geom(s, q, h);
        // tongues: a union of tapered pieces, smooth-joined to the glyph
        float td = 1e3F, th = 0.5F;
        for (auto const& sg : segs) {
            if (q.x < sg.x0 - 1.5F || q.x > sg.x1 + 1.5F || q.y < sg.y0 - 1.5F || q.y > sg.y1 + 1.5F)
                continue;
            float       t;
            const float c = taper(q, sg.a, sg.b, sg.ra, sg.rb, t);
            if (c < td) {
                td = c;
                th = sg.ha + (sg.hb - sg.ha) * t;
            }
        }
        if (td < 1e2F)
            d = sminH(d, h, td, th, s == Shape::WAIT ? 0.5F : 1.1F, h);
        return d;
    }

    float Engine::field(V2 p, float& h) const {
        const V2 q = deform(p);
        float    d = body(m_shape, m_segs, q, h);
        if (m_morph < 1.F) { // shapes melt into each other
            float       h2;
            const float d2 = body(m_prev, m_segsPrev, q, h2);
            const float k  = ease(m_morph);
            d              = d2 + (d - d2) * k;
            h              = h2 + (h - h2) * k;
        }

        // the living edge: a faint shimmer and breathing, calm at the hotspot
        const float r   = len(q);
        const float att = arrowClass(m_shape) ? smooth(1.5F, 7.F, r) : smooth(2.F, 6.F, r);
        if (att > 0.F) {
            const float FL = std::clamp(m_set.flicker, 0.F, 2.F);
            const float a  = TAU * m_flick;
            float       w  = 0.07F * FL * (1.F + 0.5F * m_hot) * (std::sin(0.7F * q.x - 0.5F * q.y + 2.F * a) + 0.6F * std::sin(0.8F * q.y + 0.4F * q.x - 3.F * a + 1.1F));
            w -= 0.1F * FL * std::sin(TAU * m_breath);
            if (m_charge > 0.F) { // held: a fine tremble
                const float t = static_cast<float>(std::fmod(m_time, 1000.0));
                w += 0.14F * m_charge * std::sin(9.1F * q.x + 61.F * t) * std::sin(8.3F * q.y - 53.F * t);
            }
            d += w * att;
        }
        return d * std::max(0.04F, m_reveal);
    }

    float Engine::ink(Shape s, V2 q) const {
        switch (s) {
            case Shape::HELP: {
                const V2 P[] = {{16.1F, 20.4F}, {16.5F, 19.3F}, {17.6F, 18.9F}, {18.7F, 19.5F}, {18.7F, 20.6F}, {17.6F, 21.5F}, {17.6F, 22.5F}};
                float    d   = circle(q, {17.6F, 24.1F}, 0.65F);
                for (int i = 0; i + 1 < 7; ++i)
                    d = std::min(d, capsule(q, P[i], P[i + 1], 0.5F));
                return d;
            }
            case Shape::COPY: return std::min(capsule(q, {15.4F, 21.6F}, {19.8F, 21.6F}, 0.6F), capsule(q, {17.6F, 19.4F}, {17.6F, 23.8F}, 0.6F));
            case Shape::ALIAS: {
                float d = capsule(q, {15.7F, 23.5F}, {19.2F, 20.0F}, 0.52F);
                d       = std::min(d, capsule(q, {19.2F, 20.0F}, {17.0F, 20.0F}, 0.52F));
                return std::min(d, capsule(q, {19.2F, 20.0F}, {19.2F, 22.2F}, 0.52F));
            }
            case Shape::CONTEXT_MENU: {
                float d = 1e3F;
                for (int i = 0; i < 3; ++i)
                    d = std::min(d, capsule(q, {16.2F, 19.8F + 1.8F * i}, {19.8F, 19.8F + 1.8F * i}, 0.42F));
                return d;
            }
            default: return 1e3F;
        }
    }

    // the flat flame layer inside the body: bands that flow from the hot end to
    // the cool end (out from the middle on radial shapes), bent by motion
    float Engine::flames(V2 q) const {
        const Info& I = info(m_shape);
        const float a = TAU * m_flow;
        if (I.radial || (I.petals > 0 && !I.arrowClass)) {
            const float r  = len(q);
            const float th = std::atan2(q.y, q.x);
            const float f  = 0.5F + 0.5F * std::sin(4.F * th + 1.3F * std::sin(0.55F * r - a) + a);
            const float g  = 0.5F + 0.5F * std::sin(0.7F * r - 2.F * a + 0.9F * std::sin(3.F * th));
            return f * g;
        }
        V2 dir = norm(sub(I.gb, I.ga));
        if (m_windAmt > 0.01F)
            dir = norm(add(dir, mulv(m_wind, 1.6F * m_windAmt)));
        const V2    off   = sub(q, I.ga);
        const float along = dot(off, dir);
        const float acr   = off.x * dir.y - off.y * dir.x;
        const float f     = 0.5F + 0.5F * std::sin(0.62F * acr + 1.5F * std::sin(0.33F * along - a) + 0.4F);
        const float g     = 0.5F + 0.5F * std::sin(0.42F * along - 2.F * a + 0.9F * std::sin(0.5F * acr + a));
        return f * g;
    }

    // a band of heat that runs along every glyph from the hot end to the cool
    // end: visible even on the thinnest shapes
    float Engine::wave(V2 q) const {
        const Info& I = info(m_shape);
        const float a = TAU * 2.F * m_flow;
        if (I.radial || (I.petals > 0 && !I.arrowClass))
            return std::sin(0.7F * len(q) - a);
        const V2 dir = norm(sub(I.gb, I.ga));
        return std::sin(0.5F * dot(sub(q, I.ga), dir) - a);
    }

    // ----------------------------------------------------------------------
    // simulation

    float Engine::rnd(float a, float b) {
        return std::uniform_real_distribution<float>(a, b)(m_rng);
    }

    void Engine::burst(V2 at, int n, float speed, float heat, bool up, bool streak) {
        if (!m_set.particles)
            return;
        for (int i = 0; i < n && m_sparks.size() < 80; ++i) {
            const float ang = up ? rnd(-PI * 0.97F, -PI * 0.03F) : rnd(0.F, TAU);
            const float sp  = speed * rnd(0.55F, 1.2F);
            m_sparks.push_back({.p      = {at.x + std::cos(ang) * 0.8F, at.y + std::sin(ang) * 0.8F},
                                .v      = {std::cos(ang) * sp, std::sin(ang) * sp},
                                .r      = rnd(0.5F, 0.85F),
                                .life   = rnd(0.35F, 0.6F),
                                .heat   = std::clamp(heat + rnd(-0.08F, 0.08F), 0.F, 1.F),
                                .buoy   = rnd(0.6F, 1.3F),
                                .streak = streak,
                                .delay  = rnd(0.F, 0.03F)});
        }
    }

    void Engine::onEvent(const Event& e) {
        const bool  FX  = m_set.clickEffects && m_set.fx > 0.F;
        const float STR = std::clamp(m_set.fx, 0.F, 2.F);
        switch (e.kind) {
            case Ev::PRESS: {
                m_pressed++;
                if (!FX)
                    break;
                // left: a golden ring, right: a crimson one, middle: both
                const float heat = e.button == 1 ? 0.72F : 0.22F;
                m_sqV += 5.F * STR;
                m_flare = std::min(1.2F, m_flare + 0.6F * STR);
                m_rings.push_back({.life = 0.4F, .r0 = 0.4F, .r1 = (e.button == 1 ? 7.4F : 6.2F) * std::sqrt(STR), .w0 = 0.8F, .heat = heat, .seed = rnd(0.F, TAU)});
                if (e.button == 2)
                    m_rings.push_back({.life = 0.42F, .r0 = 0.4F, .r1 = 8.6F * std::sqrt(STR), .w0 = 0.55F, .delay = 0.07F, .heat = 0.75F, .seed = rnd(0.F, TAU)});
                burst({0.F, 0.F}, static_cast<int>(7 * STR) + (e.button == 1 ? 3 : 0), 30.F, heat - 0.1F, false, false);
                break;
            }
            case Ev::RELEASE: {
                m_pressed = std::max(0, m_pressed - 1);
                if (!FX)
                    break;
                const float c = m_charge;
                m_sqV -= (6.F + 14.F * c) * STR; // elastic recovery: it overshoots and wobbles
                m_flare = std::min(1.5F, m_flare + (0.4F + 0.9F * c) * STR);
                const V2 C = core();
                burst(C, static_cast<int>((3 + 12 * c) * STR), 20.F + 30.F * c, 0.15F, false, true);
                if (c > 0.15F)
                    m_rings.push_back({.c = C, .life = 0.45F, .r0 = 1.F, .r1 = 4.F + 8.F * c, .w0 = 0.5F + 0.45F * c, .heat = 0.15F, .seed = rnd(0.F, TAU), .world = false});
                m_charge *= 0.3F;
                break;
            }
            case Ev::SCROLL: {
                if (!FX)
                    break;
                m_JV.x += e.x * 20.F * STR;
                m_JV.y += e.y * 20.F * STR;
                m_gustV.x -= e.x * 6.F * STR;
                m_gustV.y -= e.y * 6.F * STR;
                m_sqV += 2.F * STR;
                if (m_rings.size() < 8)
                    m_rings.push_back({.life = 0.3F, .r0 = 0.3F, .r1 = 3.8F, .w0 = 0.45F, .heat = 0.3F, .seed = rnd(0.F, TAU)});
                break;
            }
            case Ev::GUST:
                m_JV.x += e.x * 40.F * STR;
                m_gustV.x += e.x * 14.F * STR;
                if (m_set.particles)
                    for (int i = 0; i < 4; ++i)
                        m_sparks.push_back({.p = core(), .v = {e.x * rnd(18.F, 32.F), rnd(-16.F, -4.F)}, .r = rnd(0.45F, 0.75F), .life = 0.5F, .heat = 0.3F, .world = true});
                break;
            case Ev::WINDOW_OPEN:
                m_sqV -= 5.F * STR;
                m_flare = std::min(1.2F, m_flare + 0.5F);
                m_rings.push_back({.c = core(), .life = 0.5F, .r0 = 1.F, .r1 = 10.F, .w0 = 0.6F, .heat = 0.2F, .seed = rnd(0.F, TAU), .world = false});
                break;
            case Ev::WINDOW_CLOSE: burst(core(), static_cast<int>(7 * STR), 20.F, 0.5F, false, true); break;
            case Ev::URGENT: m_urgent = 2.4F; break;
            case Ev::SUBMAP: m_submap = e.x > 0.F; break;
            case Ev::IGNITE:
                if (e.x > 0.F) {
                    m_reveal = 0.05F;
                    m_revV   = 0.F;
                    m_flare  = 1.F;
                    burst(core(), 8, 22.F, 0.2F, true, false);
                }
                break;
        }
    }

    void Engine::step(const FrameInput& in) {
        const float dt = std::clamp(in.dt, 1e-4F, 0.05F);
        m_time += dt;

        if (in.shape != m_shape) {
            const bool WASHOVER = hoverShape(m_shape);
            if (m_morph >= 0.5F) {
                m_prev = m_shape;
                std::swap(m_segs, m_segsPrev);
            }
            m_shape = in.shape;
            m_morph = 0.F;
            if (hoverShape(m_shape) && !WASHOVER && m_set.fx > 0.F) {
                m_sqV -= 7.F; // it flares up into the hand
                m_flare = std::min(1.2F, m_flare + 0.5F);
                if (m_set.clickEffects)
                    m_rings.push_back({.c = {5.F, 14.F}, .life = 0.35F, .r0 = 2.F, .r1 = 11.F, .w0 = 0.45F, .heat = 0.25F, .seed = rnd(0.F, TAU), .world = false});
            }
        }
        m_morph = std::min(1.F, m_morph + dt / 0.2F);

        const float HT = hoverShape(m_shape) ? 1.F : 0.F;
        m_hot += (HT - m_hot) * std::min(1.F, dt * 7.F);
        if (std::abs(HT - m_hot) < 0.003F)
            m_hot = HT;

        for (auto const& e : in.events)
            onEvent(e);

        // idle phases (cycles per LOOP). Hover doubles the fire: still whole cycles.
        const float BOOST = 1.F + m_hot + 1.5F * m_charge;
        auto        adv   = [&](float& ph, float perLoop) { ph = fract(ph + dt * perLoop / LOOP); };
        adv(m_flow, 2.F * BOOST);
        adv(m_flick, 2.F * BOOST);
        adv(m_breath, 2.F * (1.F + m_hot));
        adv(m_emb, 2.F);
        adv(m_spin, 2.F);
        adv(m_pulse, 3.F);

        // motion
        const V2 MU = {in.moved.x / m_U, in.moved.y / m_U}; // u
        {
            const V2    VI = {MU.x / dt, MU.y / dt};
            const float a  = 1.F - std::exp(-dt / 0.05F);
            m_vel          = {m_vel.x + (VI.x - m_vel.x) * a, m_vel.y + (VI.y - m_vel.y) * a};
        }
        const float SPEED = len(m_vel);
        if (SPEED > 2.F)
            m_dir = {m_vel.x / SPEED, m_vel.y / SPEED};
        m_dragging      = m_pressed > 0 && SPEED > 30.F;
        const float MOT = std::clamp(m_set.motion, 0.F, 3.F);
        const float DRG = m_dragging ? 1.6F : 1.F;
        {
            const float st = MOT * 0.3F * clamp01(SPEED / 900.F) * DRG;
            m_stretch += (st - m_stretch) * (1.F - std::exp(-dt / 0.06F));
        }
        // the tongues trail behind the motion, and swing back slowly when it stops
        {
            const float wt = clamp01((SPEED - 25.F) / 500.F) * DRG;
            const float k  = 1.F - std::exp(-dt / (wt > m_windAmt ? 0.05F : 0.25F));
            m_windAmt += (std::min(1.F, wt) - m_windAmt) * k;
            if (SPEED > 25.F) {
                const V2    W  = {-m_dir.x, -m_dir.y};
                const float kw = 1.F - std::exp(-dt / 0.06F);
                m_wind         = norm({m_wind.x + (W.x - m_wind.x) * kw, m_wind.y + (W.y - m_wind.y) * kw});
            }
        }

        // springs, substepped: inertial lag, press squash, reveal, gust
        V2 T = {-m_vel.x * 0.009F * MOT * DRG, -m_vel.y * 0.009F * MOT * DRG};
        {
            const float L = len(T), MAX = 4.5F * DRG;
            if (L > MAX)
                T = {T.x * MAX / L, T.y * MAX / L};
        }
        const float SQT   = m_pressed > 0 && m_set.clickEffects ? 1.F + 0.25F * m_charge : 0.F;
        const int   STEPS = std::max(1, static_cast<int>(std::ceil(dt / 0.004F)));
        const float h     = dt / STEPS;
        for (int i = 0; i < STEPS; ++i) {
            constexpr float WJ = 18.F, ZJ = 0.32F;
            m_JV.x += (WJ * WJ * (T.x - m_J.x) - 2.F * ZJ * WJ * m_JV.x) * h;
            m_JV.y += (WJ * WJ * (T.y - m_J.y) - 2.F * ZJ * WJ * m_JV.y) * h;
            m_J.x += m_JV.x * h;
            m_J.y += m_JV.y * h;
            constexpr float WS = 24.F, ZS = 0.26F;
            m_sqV += (WS * WS * (SQT - m_sq) - 2.F * ZS * WS * m_sqV) * h;
            m_sq += m_sqV * h;
            constexpr float WR = 15.F, ZR = 0.36F;
            m_revV += (WR * WR * (1.F - m_reveal) - 2.F * ZR * WR * m_revV) * h;
            m_reveal += m_revV * h;
            constexpr float WG = 11.F, ZG = 0.3F;
            m_gustV.x += (-WG * WG * m_gust.x - 2.F * ZG * WG * m_gustV.x) * h;
            m_gustV.y += (-WG * WG * m_gust.y - 2.F * ZG * WG * m_gustV.y) * h;
            m_gust.x += m_gustV.x * h;
            m_gust.y += m_gustV.y * h;
        }
        {
            const float L = len(m_J);
            if (L > 8.F)
                m_J = {m_J.x * 8.F / L, m_J.y * 8.F / L};
            const float G = len(m_gust);
            if (G > 1.5F)
                m_gust = {m_gust.x * 1.5F / G, m_gust.y * 1.5F / G};
        }
        m_flare *= std::exp(-dt / 0.22F);
        if (m_flare < 0.002F)
            m_flare = 0.F;

        // hold: the fire heats up and draws sparks in
        if (m_pressed > 0 && m_set.clickEffects)
            m_charge = std::min(1.F, m_charge + dt / 1.1F);
        else
            m_charge = std::max(0.F, m_charge - dt * 2.5F);
        if (m_pressed > 0 && m_charge > 0.12F && m_set.particles && m_set.clickEffects && m_set.fx > 0.F) {
            m_gatherT -= dt;
            if (m_gatherT <= 0.F && m_sparks.size() < 80) {
                const float ang = rnd(0.F, TAU), R = rnd(8.F, 11.F);
                const V2    C   = core();
                m_sparks.push_back({.p = {C.x + std::cos(ang) * R, C.y + std::sin(ang) * R}, .r = rnd(0.5F, 0.8F), .life = 0.7F, .heat = 0.55F, .world = false, .gather = true, .streak = true});
                m_gatherT = 0.07F - 0.035F * m_charge;
            }
        }

        // loose sparks
        const V2 C = core();
        for (auto& s : m_sparks) {
            if (s.delay > 0.F) {
                s.delay -= dt;
                if (s.world)
                    s.p = sub(s.p, MU);
                continue;
            }
            s.age += dt;
            if (s.world)
                s.p = sub(s.p, MU);
            if (s.gather) {
                const V2 to = sub(C, s.p);
                s.v.x += (to.x * 80.F - s.v.x * 8.F) * dt;
                s.v.y += (to.y * 80.F - s.v.y * 8.F) * dt;
                if (len(to) < 1.5F)
                    s.age = s.life;
            } else {
                s.v.y -= 38.F * s.buoy * dt; // embers rise
                const float k = std::exp(-2.2F * dt);
                s.v           = {s.v.x * k, s.v.y * k};
            }
            s.p = add(s.p, mulv(s.v, dt));
        }
        const float LIM = CANVAS;
        std::erase_if(m_sparks, [&](const Spark& s) { return s.age >= s.life || std::abs(s.p.x) > LIM || std::abs(s.p.y) > LIM; });
        for (auto& r : m_rings) {
            r.age += dt;
            if (r.world)
                r.c = sub(r.c, MU);
        }
        std::erase_if(m_rings, [](const Ring& r) { return r.age - r.delay >= r.life; });

        // the tongues, petals and embers of this frame (and of the shape melting away)
        build(m_shape, m_segs, &m_embers);
        if (m_morph < 1.F)
            build(m_prev, m_segsPrev, nullptr);

        // fast motion sheds embers off the tongue tips
        if (m_set.particles && MOT > 0.F && m_set.fx > 0.F && SPEED > 140.F) {
            m_shedT += dt * std::min(30.F, (SPEED - 140.F) / 30.F) * DRG * std::clamp(m_set.fx, 0.F, 2.F);
            while (m_shedT >= 1.F && m_sparks.size() < 80) {
                m_shedT -= 1.F;
                V2 at = C;
                if (!m_segs.empty()) {
                    const auto& sg = m_segs[static_cast<size_t>(rnd(0.F, static_cast<float>(m_segs.size()) - 0.01F))];
                    at             = sg.b;
                }
                m_sparks.push_back({.p    = add(at, {rnd(-1.F, 1.F), rnd(-1.F, 1.F)}),
                                    .v    = {m_wind.x * SPEED * 0.03F + rnd(-6.F, 6.F), m_wind.y * SPEED * 0.03F + rnd(-8.F, 2.F)},
                                    .r    = rnd(0.45F, 0.85F),
                                    .life = rnd(0.3F, 0.5F),
                                    .heat = rnd(0.3F, 0.6F),
                                    .buoy = rnd(0.5F, 1.2F)});
            }
            m_shedT = std::min(m_shedT, 1.F);
        }

        m_urgent = std::max(0.F, m_urgent - dt);
        m_submapK += ((m_submap ? 1.F : 0.F) - m_submapK) * std::min(1.F, dt * 6.F);
    }

    // ----------------------------------------------------------------------
    // rendering

    void Engine::render(uint8_t* out, int stride) {
        const int   P = m_P;
        const float K = upx();
        const V2    O = originPx();
        auto        G = [&](float x, float y) { return V2{(x - O.x) / K, (y - O.y) / K}; };

        // glow strength: hover, hold, flare, submap, urgency
        const float FX    = std::clamp(m_set.fx, 0.F, 2.F);
        const float PULSE = 0.5F + 0.5F * std::sin(TAU * m_breath);
        const float URG   = m_urgent > 0.F ? std::min(1.F, m_urgent) * (0.5F + 0.5F * std::sin(static_cast<float>(m_time) * TAU * 2.F)) : 0.F;
        const float GLOW  = std::min(0.8F, FX * (0.24F * m_hot * (0.7F + 0.3F * PULSE) + 0.45F * m_charge + 0.25F * std::min(1.F, m_flare) + 0.22F * m_submapK) + 0.5F * URG);
        const Col   GLC   = mix(mix(GLOWC, ramp(0.12F), 0.5F * m_charge), SUBMAPC, m_submapK * (1.F - m_charge));
        const float GLOWR = 2.4F * K;

        // pass 1: the field, buffer px. Tiles far from any edge take their centre's value.
        constexpr int TS     = 6;
        const float   MARGIN = 3.5F * K + 6.F;
        for (int ty = 0; ty < P; ty += TS)
            for (int tx = 0; tx < P; tx += TS) {
                const int   X1 = std::min(P, tx + TS), Y1 = std::min(P, ty + TS);
                float       heat;
                const float DC = field(G(0.5F * (tx + X1), 0.5F * (ty + Y1)), heat) * K;
                const float RR = 0.71F * TS + 1.F;
                if (DC > RR + MARGIN || DC < -(RR + 2.5F * K + 3.F)) {
                    for (int y = ty; y < Y1; ++y)
                        for (int x = tx; x < X1; ++x) {
                            m_D[static_cast<size_t>(y) * P + x] = DC;
                            m_T[static_cast<size_t>(y) * P + x] = heat;
                        }
                    continue;
                }
                for (int y = ty; y < Y1; ++y)
                    for (int x = tx; x < X1; ++x) {
                        const size_t i = static_cast<size_t>(y) * P + x;
                        m_D[i]         = field(G(x + 0.5F, y + 0.5F), m_T[i]) * K;
                    }
            }

        auto D = [&](float fx, float fy) { // bilinear, pixel centres
            const float  gx = std::clamp(fx - 0.5F, 0.F, P - 1.001F), gy = std::clamp(fy - 0.5F, 0.F, P - 1.001F);
            const int    ix = static_cast<int>(gx), iy = static_cast<int>(gy);
            const float  ax = gx - ix, ay = gy - iy;
            const float* r0 = &m_D[static_cast<size_t>(iy) * P + ix];
            const float* r1 = r0 + P;
            return (r0[0] * (1.F - ax) + r0[1] * ax) * (1.F - ay) + (r1[0] * (1.F - ax) + r1[1] * ax) * ay;
        };

        const float OW  = std::max(1.0F, 0.7F * K);               // outline
        const V2    SHO = {0.35F * K + 0.4F, 0.95F * K + 0.6F};   // drop shadow offset
        const V2    SDO = {0.6F * K, 0.85F * K};                  // rim shade probe (lower right)
        const V2    HLO = {-0.45F * K - 0.2F, -0.6F * K - 0.2F};  // hot rim probe (upper left)
        const Info& INF = info(m_shape);
        const float GLK = ease(m_morph);
        const float CHG = m_charge * (0.65F + 0.35F * std::sin(static_cast<float>(std::fmod(m_time, 1000.0)) * 18.F));
        const float FW  = std::clamp(0.5F / K, 0.03F, 0.2F);    // flame layer edge width (anti-aliasing)
        const float WAVEK = std::clamp(m_set.flicker, 0.F, 2.F) * (1.F + 0.5F * m_hot) * GLK;
        const float BRE = 0.04F * std::sin(TAU * m_breath) * std::clamp(m_set.flicker, 0.F, 2.F);

        struct RingNow {
            V2    c;
            float R, w, a, seed, heat;
        };
        std::vector<RingNow> rings;
        for (auto const& rp : m_rings) {
            const float a = rp.age - rp.delay;
            if (a < 0.F)
                continue;
            const float u = a / rp.life;
            rings.push_back({rp.c, rp.r0 + (rp.r1 - rp.r0) * easeOut(u), std::max(0.2F, rp.w0 * std::pow(1.F - u, 0.8F)), (1.F - u * u) * (u < 0.1F ? u / 0.1F : 1.F), rp.seed,
                             std::clamp(rp.heat + 0.55F * u, 0.F, 1.F)});
        }
        // sparks and embers this frame, in glyph space (they are not deformed)
        struct Dot {
            V2    p, tail;
            float r, a, heat;
            bool  streak;
        };
        std::vector<Dot> dots;
        for (auto const& s : m_sparks) {
            if (s.delay > 0.F)
                continue;
            const float u = s.age / s.life;
            const float r = s.r * (1.F - u * u);
            if (r < 0.2F)
                continue;
            const V2 tail = s.streak ? sub(s.p, mulv(s.v, 0.045F)) : s.p;
            dots.push_back({s.p, tail, r, 1.F - smooth(0.6F, 1.F, u), std::clamp(s.heat + 0.5F * u, 0.F, 1.F), s.streak});
        }
        for (auto const& e : m_embers)
            if (e.a > 0.02F && e.r > 0.18F)
                dots.push_back({e.p, e.p, e.r * GLK, e.a * GLK, e.heat, false});

        for (int y = 0; y < P; ++y) {
            uint8_t* o = out + static_cast<size_t>(y) * stride;
            for (int x = 0; x < P; ++x, o += 4) {
                const size_t I  = static_cast<size_t>(y) * P + x;
                const float  DV = m_D[I];
                const float  fx = x + 0.5F, fy = y + 0.5F;
                float        R = 0.F, Gc = 0.F, B = 0.F, A = 0.F; // premultiplied
                auto         over = [&](Col c, float a) {
                    if (a <= 0.F)
                        return;
                    R  = c.r * a + R * (1.F - a);
                    Gc = c.g * a + Gc * (1.F - a);
                    B  = c.b * a + B * (1.F - a);
                    A  = a + A * (1.F - a);
                };

                if (DV > MARGIN + 4.F && GLOW <= 0.F && rings.empty() && dots.empty()) {
                    const float DS = D(fx - SHO.x, fy - SHO.y);
                    if (DS > 2.F * K + 2.F) {
                        o[0] = o[1] = o[2] = o[3] = 0;
                        continue;
                    }
                }

                // glow halo
                if (GLOW > 0.F && DV > 0.F)
                    over(GLC, GLOW * std::exp(-DV / GLOWR) * 0.8F);
                // soft drop shadow
                {
                    const float DS = D(fx - SHO.x, fy - SHO.y);
                    over(SHADOW, 0.38F * (1.F - smooth(-1.2F, 1.2F + 0.7F * K, DS)));
                }
                const V2 g = G(fx, fy);
                // flame rings: a crown of flame teeth round a thin band, behind the body
                for (auto const& rw : rings) {
                    const V2    dv = sub(g, rw.c);
                    const float dl = len(dv);
                    if (dl - rw.R > rw.w * 2.2F + 2.F || rw.R - dl > rw.w + 2.F)
                        continue;
                    const float th    = std::atan2(dv.y, dv.x);
                    const float tooth = std::pow(0.5F + 0.5F * std::sin(9.F * th + rw.seed), 3.F);
                    const float lo    = rw.R - rw.w * 0.6F, hi = rw.R + rw.w * (0.4F + 1.6F * tooth);
                    const float dr    = (std::max(lo - dl, dl - hi)) * K;
                    over(OUTLINE, 0.5F * rw.a * clamp01(0.5F - (dr - OW * 0.7F)));
                    over(ramp(rw.heat + 0.25F * clamp01((dl - rw.R) / std::max(0.3F, hi - rw.R))), rw.a * clamp01(0.5F - dr));
                }
                // sparks and embers: flat diamonds, streaks when they fly fast
                for (auto const& d : dots) {
                    if (std::abs(g.x - d.p.x) > d.r + 3.F + std::abs(d.p.x - d.tail.x) || std::abs(g.y - d.p.y) > d.r + 3.F + std::abs(d.p.y - d.tail.y))
                        continue;
                    float dd;
                    if (d.streak) {
                        float t;
                        dd = taper(g, d.p, d.tail, d.r, d.r * 0.15F, t);
                    } else
                        dd = diamond(g, d.p, d.r * 1.3F);
                    dd *= K;
                    over(OUTLINE, 0.55F * d.a * clamp01(0.5F - (dd - OW * 0.6F)));
                    over(ramp(d.heat), d.a * clamp01(0.5F - dd));
                }
                // outline
                over(OUTLINE, clamp01(0.5F - (DV - OW)));

                const float CB = clamp01(0.5F - DV);
                if (CB > 0.F) {
                    const V2 q = deform(g);
                    float    h = m_T[I] + BRE + 0.085F * wave(q) * WAVEK;
                    // flat flame layers, two tones, away from the edge
                    const float DEEP = clamp01((-DV - 0.6F * K) / (0.6F * K + 0.6F));
                    if (DEEP > 0.F) {
                        const float F  = flames(q);
                        const float l1 = smooth(0.30F - FW, 0.30F + FW, F);
                        const float l2 = smooth(0.62F - FW, 0.62F + FW, F);
                        h -= (0.15F * l1 + 0.13F * l2) * DEEP * (1.F + 0.4F * m_hot);
                    }
                    // flat rim shading: deeper where the edge is just below / right,
                    // hotter where it is just above / left
                    const float S  = smooth(-0.5F, 0.5F, D(fx + SDO.x, fy + SDO.y));
                    const float HI = smooth(-0.5F, 0.5F, D(fx + HLO.x, fy + HLO.y)) * (1.F - S);
                    h += 0.2F * S - 0.16F * HI;
                    h -= 0.32F * CHG + 0.06F * m_hot + 0.18F * std::min(1.F, m_flare);
                    Col c = ramp(h);
                    if (URG > 0.F)
                        c = mix(c, ramp(0.F), 0.5F * URG);
                    if (INF.ink) {
                        const float di = ink(m_shape, q) * K;
                        c              = mix(c, INKC, clamp01(0.5F - di) * GLK);
                    }
                    over(c, CB);
                }

                const float AA = clamp01(A);
                o[0]           = static_cast<uint8_t>(std::min(B, AA) * 255.F + 0.5F);
                o[1]           = static_cast<uint8_t>(std::min(Gc, AA) * 255.F + 0.5F);
                o[2]           = static_cast<uint8_t>(std::min(R, AA) * 255.F + 0.5F);
                o[3]           = static_cast<uint8_t>(AA * 255.F + 0.5F);
            }
        }
    }

    float Engine::desiredFps(float maxFps) const {
        const float SQT  = m_pressed > 0 ? 1.F : 0.F;
        const bool  BUSY = !m_sparks.empty() || !m_rings.empty() || len(m_JV) > 0.3F || len(m_J) > 0.05F || std::abs(m_sqV) > 0.2F || std::abs(m_sq - SQT) > 0.02F ||
            m_reveal < 0.995F || m_morph < 1.F || (m_hot > 0.F && m_hot < 1.F) || m_charge > 0.F || m_urgent > 0.F || m_stretch > 0.005F || len(m_vel) > 2.F ||
            m_windAmt > 0.01F || m_flare > 0.F || len(m_gustV) > 0.05F;
        if (BUSY)
            return maxFps;
        // always alive: the idle fire looks smooth at 60
        return std::min(maxFps, 60.F);
    }

    std::string Engine::debug() const {
        return std::format("shape {} P {} L {:.1f} U {:.2f} hot {:.2f} charge {:.2f} flare {:.2f} sq {:.2f} J {:.2f},{:.2f} stretch {:.2f} wind {:.2f} segs {} sparks {} rings {} speed {:.0f}",
                           shapeName(m_shape), m_P, m_L, m_U, m_hot, m_charge, m_flare, m_sq, m_J.x, m_J.y, m_stretch, m_windAmt, m_segs.size(), m_sparks.size(), m_rings.size(),
                           len(m_vel));
    }
}
