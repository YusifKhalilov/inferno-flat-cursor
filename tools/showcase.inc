// showcase.inc: frames for the README GIFs, rendered by the engine itself.
// Included by preview.cpp inside its anonymous namespace (after writePng and
// loopSettings), with the engine's namespace in use.
//
//   demo BG.rgba W H OUTDIR [--size N]
//       a scripted session over a mock UI (BG.rgba: raw RGBA, W x H): idle,
//       movement, hover, click, hold, release, text, grab, drag, loading.
//       Writes OUTDIR/fNNN.png and OUTDIR/captions.txt ("frame caption").
//   gallery OUTDIR [--size N] [--frames F]
//       every shape's idle loop in a grid. Writes OUTDIR/fNNN.png,
//       OUTDIR/labels.txt ("cx cy name") and OUTDIR/size.txt ("W H").

struct Canvas {
    int                  W = 0, H = 0;
    std::vector<uint8_t> px; // RGBA, opaque
};

// premultiplied BGRA (P x P) over an opaque RGBA canvas
void blit(Canvas& c, const std::vector<uint8_t>& bgra, int P, int ox, int oy) {
    for (int y = 0; y < P; ++y) {
        const int cy = oy + y;
        if (cy < 0 || cy >= c.H)
            continue;
        for (int x = 0; x < P; ++x) {
            const int cx = ox + x;
            if (cx < 0 || cx >= c.W)
                continue;
            const uint8_t* s = bgra.data() + (static_cast<size_t>(y) * P + x) * 4;
            if (s[3] == 0)
                continue;
            uint8_t*    d = c.px.data() + (static_cast<size_t>(cy) * c.W + cx) * 4;
            const float k = 1.F - s[3] / 255.F;
            d[0]          = static_cast<uint8_t>(std::min(255.F, s[2] + d[0] * k + 0.5F));
            d[1]          = static_cast<uint8_t>(std::min(255.F, s[1] + d[1] * k + 0.5F));
            d[2]          = static_cast<uint8_t>(std::min(255.F, s[0] + d[2] * k + 0.5F));
        }
    }
}

float easeInOut(float t) {
    t = std::clamp(t, 0.F, 1.F);
    return t * t * (3.F - 2.F * t);
}

int showcaseDemo(const std::string& bgPath, int W, int H, const std::string& out, const Settings& set) {
    Canvas bg{W, H, {}};
    {
        std::ifstream f(bgPath, std::ios::binary);
        bg.px.resize(static_cast<size_t>(W) * H * 4);
        if (!f.read(reinterpret_cast<char*>(bg.px.data()), static_cast<long>(bg.px.size()))) {
            std::fprintf(stderr, "cannot read %dx%d RGBA from %s\n", W, H, bgPath.c_str());
            return 2;
        }
    }
    std::filesystem::create_directories(out);

    // the mock UI (same rectangles as tools/make-gifs.sh draws)
    struct Zone {
        float x0, y0, x1, y1;
        Shape idle, held;
    };
    const Zone ZONES[] = {
        {60, 110, 250, 170, Shape::POINTER, Shape::POINTER}, // button
        {330, 110, 590, 170, Shape::TEXT, Shape::TEXT},      // text field
        {60, 220, 250, 310, Shape::GRAB, Shape::GRABBING},   // draggable card
        {330, 220, 590, 310, Shape::WAIT, Shape::WAIT},      // busy area
    };
    struct Key {
        float t, x, y;
    };
    const Key KEYS[] = {
        {0.0F, 296, 76},  {1.4F, 296, 76},                                  // idle
        {2.2F, 150, 138}, {4.9F, 150, 138},                                 // button: hover, click, hold
        {5.6F, 450, 140}, {6.5F, 450, 140},                                 // text field
        {7.2F, 150, 262}, {7.6F, 150, 262},                                 // card: grab
        {8.0F, 218, 236}, {8.45F, 96, 292}, {8.9F, 176, 258},               // drag it around
        {9.6F, 462, 262}, {11.2F, 462, 262},                                // busy: loading
    };
    struct Act {
        float t;
        Ev    ev;
    };
    const Act ACTS[] = {{2.95F, Ev::PRESS}, {3.08F, Ev::RELEASE}, {3.55F, Ev::PRESS}, {4.6F, Ev::RELEASE}, {7.6F, Ev::PRESS}, {8.95F, Ev::RELEASE}};
    struct Cap {
        float       t;
        const char* text;
    };
    const Cap CAPS[] = {{0.0F, "Idle: alive even when the mouse is still"},
                        {1.4F, "Movement: stretch and trail"},
                        {2.2F, "Hover a link: the hand, more energy"},
                        {2.95F, "Click"},
                        {3.55F, "Hold: building tension"},
                        {4.6F, "Release: elastic recovery"},
                        {4.9F, "Movement"},
                        {5.6F, "Text"},
                        {6.5F, "Movement"},
                        {7.2F, "Grab"},
                        {7.6F, "Drag"},
                        {8.95F, "Release"},
                        {9.6F, "Loading"}};

    const float T1 = KEYS[std::size(KEYS) - 1].t;
    auto        pos = [&](float t) {
        for (size_t i = 0; i + 1 < std::size(KEYS); ++i)
            if (t <= KEYS[i + 1].t) {
                const float k = easeInOut((t - KEYS[i].t) / std::max(1e-3F, KEYS[i + 1].t - KEYS[i].t));
                return V2{KEYS[i].x + (KEYS[i + 1].x - KEYS[i].x) * k, KEYS[i].y + (KEYS[i + 1].y - KEYS[i].y) * k};
            }
        return V2{KEYS[std::size(KEYS) - 1].x, KEYS[std::size(KEYS) - 1].y};
    };

    Engine          eng(set);
    constexpr float SIM = 1.F / 120.F, FPS = 20.F;
    int             pressed = 0, frame = 0;
    size_t          act     = 0;
    float           nextOut = 0.F;
    V2              last    = pos(0.F);
    std::ofstream   caps(out + "/captions.txt");
    for (float t = 0.F; t <= T1 + 1e-4F; t += SIM) {
        FrameInput in;
        in.dt = SIM;
        const V2 P = pos(t);
        in.moved   = {P.x - last.x, P.y - last.y};
        last       = P;
        while (act < std::size(ACTS) && ACTS[act].t <= t) {
            in.events.push_back({.kind = ACTS[act].ev});
            pressed += ACTS[act].ev == Ev::PRESS ? 1 : -1;
            ++act;
        }
        in.shape = Shape::ARROW;
        for (auto const& z : ZONES)
            if (P.x >= z.x0 && P.x <= z.x1 && P.y >= z.y0 && P.y <= z.y1)
                in.shape = pressed > 0 ? z.held : z.idle;
        eng.step(in);
        if (t + 1e-4F >= nextOut) {
            nextOut += 1.F / FPS;
            const int            PX = eng.pixelSize();
            std::vector<uint8_t> cur(static_cast<size_t>(PX) * PX * 4);
            eng.render(cur.data(), PX * 4);
            Canvas   c  = bg;
            const V2 HS = eng.hotspot();
            blit(c, cur, PX, static_cast<int>(std::lround(P.x - HS.x)), static_cast<int>(std::lround(P.y - HS.y)));
            writePng(out + "/" + std::format("f{:03d}.png", frame), W, H, c.px);
            const char* cap = CAPS[0].text;
            for (auto const& cp : CAPS)
                if (cp.t <= t + 1e-4F)
                    cap = cp.text;
            caps << frame << " " << cap << "\n";
            ++frame;
        }
    }
    std::printf("demo: %d frames, %.1f s\n", frame, T1);
    return 0;
}

int showcaseGallery(const std::string& out, const Settings& base, int frames) {
    std::filesystem::create_directories(out);
    const Settings S   = loopSettings(base);
    const int      N   = static_cast<int>(Shape::COUNT);
    constexpr int  COLS = 6, CW = 112, CH = 124, LABEL = 22, PAD = 8;
    const int      ROWS = (N + COLS - 1) / COLS;
    const int      W = COLS * CW + 2 * PAD, H = ROWS * CH + 2 * PAD;
    const uint8_t  BG[3] = {0x16, 0x13, 0x1d};

    std::vector<Engine> engs;
    std::vector<V2>     centre; // where each shape's glyph is centred in its canvas
    for (int s = 0; s < N; ++s) {
        engs.emplace_back(S);
        FrameInput in;
        in.shape = static_cast<Shape>(s);
        in.dt    = 1.F / 60.F;
        for (int i = 0; i < 60; ++i) // settle (hover fade-ins and the like)
            engs.back().step(in);
        const int            P = engs.back().pixelSize();
        std::vector<uint8_t> f(static_cast<size_t>(P) * P * 4);
        engs.back().render(f.data(), P * 4);
        int x0 = P, y0 = P, x1 = 0, y1 = 0;
        for (int y = 0; y < P; ++y)
            for (int x = 0; x < P; ++x)
                if (f[(static_cast<size_t>(y) * P + x) * 4 + 3] > 40)
                    x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        centre.push_back({0.5F * (x0 + x1), 0.5F * (y0 + y1)});
    }
    {
        std::ofstream lab(out + "/labels.txt");
        for (int s = 0; s < N; ++s)
            lab << PAD + (s % COLS) * CW + CW / 2 << " " << PAD + (s / COLS) * CH + CH - LABEL / 2 - 2 << " " << shapeName(static_cast<Shape>(s)) << "\n";
        std::ofstream sz(out + "/size.txt");
        sz << W << " " << H << "\n";
    }
    for (int fr = 0; fr < frames; ++fr) {
        Canvas c{W, H, std::vector<uint8_t>(static_cast<size_t>(W) * H * 4)};
        for (size_t i = 0; i < c.px.size(); i += 4)
            c.px[i] = BG[0], c.px[i + 1] = BG[1], c.px[i + 2] = BG[2], c.px[i + 3] = 255;
        for (int s = 0; s < N; ++s) {
            Engine&              e = engs[s];
            const int            P = e.pixelSize();
            std::vector<uint8_t> f(static_cast<size_t>(P) * P * 4);
            e.render(f.data(), P * 4);
            const int cx = PAD + (s % COLS) * CW + CW / 2, cy = PAD + (s / COLS) * CH + (CH - LABEL) / 2;
            blit(c, f, P, cx - static_cast<int>(centre[s].x), cy - static_cast<int>(centre[s].y));
            // one LOOP over all frames: the GIF loops seamlessly
            FrameInput in;
            in.shape            = static_cast<Shape>(s);
            const int SUB       = 4;
            in.dt               = LOOP / frames / SUB;
            for (int k = 0; k < SUB; ++k)
                e.step(in);
        }
        writePng(out + "/" + std::format("f{:03d}.png", fr), W, H, c.px);
    }
    std::printf("gallery: %d frames, %dx%d\n", frames, W, H);
    return 0;
}
