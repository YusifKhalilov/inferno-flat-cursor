// infpreview: renders Inferno Flat offline.
//
//   infpreview sheet SCENARIO OUT.png [--size N] [--scale S] [--zoom Z] [--glyph A] [--flickerW] [--cols C]
//       contact sheet of a scripted scenario, every frame over a dark and a light
//       background. Scenarios: rest hover click hold drag scroll sweep shapes events show
//   infpreview bench [--size N]
//   infpreview export OUTDIR [--size N] [--frames F] [--fps R]
//       a seamless loop per shape as raw premultiplied BGRA files
//       (OUTDIR/<shape>/NNN.bgra) plus meta.txt and names.txt, for the Xcursor theme
//   demo BG.rgba W H OUTDIR [--size N] | gallery OUTDIR [--size N] [--frames F]
//       frames for the README GIFs (see showcase.inc and make-gifs.sh)

#include "../engine/inferno.hpp"

#include <zlib.h>

#include <algorithm>
#include <chrono>
#include <format>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

using namespace INF;

namespace {

    void writePng(const std::string& path, int w, int h, const std::vector<uint8_t>& rgba) {
        std::vector<uint8_t> raw;
        raw.reserve(static_cast<size_t>(h) * (w * 4 + 1));
        for (int y = 0; y < h; ++y) {
            raw.push_back(0);
            raw.insert(raw.end(), rgba.begin() + static_cast<long>(y) * w * 4, rgba.begin() + static_cast<long>(y + 1) * w * 4);
        }
        uLongf               zlen = compressBound(raw.size());
        std::vector<uint8_t> z(zlen);
        compress2(z.data(), &zlen, raw.data(), raw.size(), 6);
        z.resize(zlen);
        std::ofstream f(path, std::ios::binary);
        auto          be32 = [&](uint32_t v) {
            uint8_t b[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)};
            f.write(reinterpret_cast<char*>(b), 4);
        };
        auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
            be32(static_cast<uint32_t>(data.size()));
            uLong crc = crc32(0, reinterpret_cast<const Bytef*>(type), 4);
            if (!data.empty())
                crc = crc32(crc, data.data(), data.size());
            f.write(type, 4);
            f.write(reinterpret_cast<const char*>(data.data()), static_cast<long>(data.size()));
            be32(static_cast<uint32_t>(crc));
        };
        const uint8_t SIG[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
        f.write(reinterpret_cast<const char*>(SIG), 8);
        std::vector<uint8_t> ihdr = {uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w), uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 6, 0, 0, 0};
        chunk("IHDR", ihdr);
        chunk("IDAT", z);
        chunk("IEND", {});
    }

    // the settings of a seamless idle loop (Xcursor theme, gallery GIF)
    Settings loopSettings(Settings s) {
        s.ambient   = true; // the idle embers are deterministic: part of the loop
        s.particles = false; // live sparks are random: they would break the loop
        return s;
    }

    struct Sheet {
        int                               cols = 6, zoom = 3, P = 0;
        std::vector<std::vector<uint8_t>> frames;
        std::vector<int>                  sizes;

        void add(const std::vector<uint8_t>& f, int p) {
            frames.push_back(f);
            sizes.push_back(p);
            P = std::max(P, p);
        }

        void save(const std::string& path) {
            const int N  = static_cast<int>(frames.size());
            const int C  = std::min(cols, N);
            const int R  = (N + C - 1) / C;
            const int CW = P * zoom + 4;
            const int W  = C * CW;
            const int H  = R * 3 * CW;
            std::vector<uint8_t> img(static_cast<size_t>(W) * H * 4, 0);
            const uint8_t        BG[3][3] = {{0x11, 0x12, 0x1d}, {0xee, 0xec, 0xe8}, {0x2b, 0x5a, 0x9c}};
            for (int i = 0; i < N; ++i) {
                const int p  = sizes[i];
                const int CX = (i % C) * CW + 2;
                for (int b = 0; b < 3; ++b) {
                    const int CY = ((i / C) * 3 + b) * CW + 2;
                    for (int y = 0; y < P * zoom; ++y)
                        for (int x = 0; x < P * zoom; ++x) {
                            uint8_t*  d  = img.data() + (static_cast<size_t>(CY + y) * W + CX + x) * 4;
                            const int sx = x / zoom, sy = y / zoom;
                            float     s[4] = {0, 0, 0, 0};
                            if (sx < p && sy < p) {
                                const uint8_t* q = frames[i].data() + (static_cast<size_t>(sy) * p + sx) * 4;
                                s[0] = q[0], s[1] = q[1], s[2] = q[2], s[3] = q[3];
                            }
                            const float A = s[3] / 255.F;
                            d[0]          = static_cast<uint8_t>(std::min(255.F, s[2] + BG[b][0] * (1.F - A)));
                            d[1]          = static_cast<uint8_t>(std::min(255.F, s[1] + BG[b][1] * (1.F - A)));
                            d[2]          = static_cast<uint8_t>(std::min(255.F, s[0] + BG[b][2] * (1.F - A)));
                            d[3]          = 255;
                        }
                }
            }
            writePng(path, W, H, img);
        }
    };

    struct Runner {
        Engine             eng;
        float              fps   = 120.F;
        Shape              shape = Shape::ARROW;
        std::vector<Event> pending;
        double             t = 0.0;

        explicit Runner(const Settings& s) : eng(s) {}
        std::vector<uint8_t> frame() {
            std::vector<uint8_t> f(static_cast<size_t>(eng.pixelSize()) * eng.pixelSize() * 4);
            eng.render(f.data(), eng.pixelSize() * 4);
            return f;
        }
        void run(float secs, const std::function<V2(double)>& vel = nullptr) {
            const int N = std::max(1, static_cast<int>(std::lround(secs * fps)));
            for (int i = 0; i < N; ++i) {
                FrameInput in;
                in.dt    = 1.F / fps;
                in.shape = shape;
                if (vel) {
                    const V2 V = vel(t);
                    in.moved   = {V.x / fps, V.y / fps};
                }
                in.events = std::move(pending);
                pending.clear();
                eng.step(in);
                t += 1.0 / fps;
            }
        }
        void ev(Ev k, int b = 0, float x = 0, float y = 0) {
            pending.push_back({.kind = k, .button = b, .x = x, .y = y});
        }
    };

    struct Args {
        Settings set;
        int      zoom   = 4;
        int      cols   = 6;
        bool     idle   = false;
        int      frames = 60;
        float    fps    = 15.F;
    };

    void scenario(const std::string& name, Runner& r, Sheet& sh) {
        auto grab = [&] { sh.add(r.frame(), r.eng.pixelSize()); };
        if (name.starts_with("loop:")) {
            const auto SH = shapeFromName(name.substr(5));
            if (!SH) {
                std::fprintf(stderr, "unknown shape %s\n", name.c_str() + 5);
                std::exit(2);
            }
            r.shape = *SH;
            r.run(1.5F);
            for (int i = 0; i < 12; ++i) {
                grab();
                r.run(LOOP / 12.F);
            }
        } else if (name == "rest") {
            r.run(0.5F);
            for (int i = 0; i < 12; ++i) {
                grab();
                r.run(LOOP / 12.F);
            }
        } else if (name == "still" || name == "stillhover") {
            if (name == "stillhover")
                r.shape = Shape::POINTER;
            r.run(1.17F);
            grab();
        } else if (name == "hover") {
            r.run(1.F);
            grab();
            r.shape = Shape::POINTER;
            for (int i = 0; i < 5; ++i) {
                r.run(0.06F);
                grab();
            }
            for (int i = 0; i < 6; ++i) {
                r.run(0.5F);
                grab();
            }
        } else if (name == "hold") {
            r.run(1.F);
            r.ev(Ev::PRESS, 0);
            for (int i = 0; i < 8; ++i) {
                r.run(0.1F);
                grab();
            }
            r.ev(Ev::RELEASE, 0);
            for (int i = 0; i < 4; ++i) {
                r.run(0.06F);
                grab();
            }
        } else if (name == "click") {
            r.run(1.F);
            grab();
            r.ev(Ev::PRESS, 0);
            r.run(1.F / r.fps);
            for (int i = 0; i < 5; ++i) {
                grab();
                r.run(0.05F);
            }
            r.ev(Ev::RELEASE, 0);
            r.run(1.F / r.fps);
            for (int i = 0; i < 5; ++i) {
                grab();
                r.run(0.05F);
            }
            r.ev(Ev::PRESS, 1);
            r.run(0.06F);
            grab();
            r.run(0.12F);
            grab();
            r.ev(Ev::RELEASE, 1);
            r.run(0.4F);
            r.ev(Ev::PRESS, 2);
            r.run(0.06F);
            grab();
            r.run(0.1F);
            grab();
            r.ev(Ev::RELEASE, 2);
            r.run(0.12F);
            grab();
        } else if (name == "drag") {
            r.run(1.F);
            r.ev(Ev::PRESS, 0);
            r.run(0.4F);
            grab();
            for (int i = 0; i < 6; ++i) {
                r.run(0.06F, [](double t) { return V2{static_cast<float>(900.0 * std::cos(t * 5)), static_cast<float>(700.0 * std::sin(t * 5))}; });
                grab();
            }
            r.ev(Ev::RELEASE, 0);
            r.run(0.05F);
            grab();
        } else if (name == "sweep") {
            r.run(1.F);
            for (int d = 0; d < 4; ++d) {
                const float A = d * 3.14159F / 2.F + 0.4F;
                r.run(0.1F, [A](double) { return V2{std::cos(A) * 1600.F, std::sin(A) * 1600.F}; });
                grab();
                r.run(0.08F);
                grab();
                r.run(0.3F);
            }
        } else if (name == "scroll") {
            r.run(1.F);
            for (int i = 0; i < 6; ++i) {
                r.ev(Ev::SCROLL, 0, i == 5 ? 1.F : 0.F, i < 3 ? 1.F : (i < 5 ? -1.F : 0.F));
                r.run(0.08F);
                grab();
            }
        } else if (name == "shapes") {
            for (int s = 0; s < static_cast<int>(Shape::COUNT); ++s) {
                r.shape = static_cast<Shape>(s);
                r.run(s == 0 ? 1.F : 0.6F);
                grab();
            }
        } else if (name == "events") {
            r.run(1.F);
            r.ev(Ev::GUST, 0, 1.F);
            r.run(0.08F);
            grab();
            r.ev(Ev::WINDOW_OPEN);
            r.run(0.12F);
            grab();
            r.ev(Ev::WINDOW_CLOSE);
            r.run(0.12F);
            grab();
            r.ev(Ev::URGENT);
            r.run(0.1F);
            grab();
            r.ev(Ev::SUBMAP, 0, 1.F);
            r.run(0.5F);
            grab();
            r.ev(Ev::SUBMAP, 0, 0.F);
            r.run(0.5F);
            grab();
        } else if (name == "show") {
            r.run(0.5F);
            r.ev(Ev::IGNITE, 0, 1.F);
            for (int i = 0; i < 8; ++i) {
                r.run(0.045F);
                grab();
            }
        } else {
            std::fprintf(stderr, "unknown scenario %s\n", name.c_str());
            std::exit(2);
        }
    }

#include "showcase.inc"

    Args parse(int argc, char** argv, int from) {
        Args a;
        for (int i = from; i + 1 < argc; i += 2) {
            const std::string K = argv[i];
            const float       V = std::stof(argv[i + 1]);
            if (K == "--size")
                a.set.cursorSize = V;
            else if (K == "--scale")
                a.set.scale = V;
            else if (K == "--zoom")
                a.zoom = static_cast<int>(V);
            else if (K == "--frames")
                a.frames = static_cast<int>(V);
            else if (K == "--fps")
                a.fps = V;
            else if (K == "--glyph")
                a.set.glyphScale = V;
            else if (K == "--flicker")
                a.set.flicker= V;
            else if (K == "--motion")
                a.set.motion = V;
            else if (K == "--idle")
                a.idle = V > 0.F;
            else if (K == "--cols")
                a.cols = static_cast<int>(V);
            else if (K == "--fx")
                a.set.fx = V;
        }
        return a;
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: infpreview sheet SCENARIO OUT.png [opts] | bench [opts] | export OUTDIR [opts]\n");
        return 2;
    }
    const std::string MODE = argv[1];

    if (MODE == "sheet" && argc >= 4) {
        Args   a = parse(argc, argv, 4);
        Runner r(a.set);
        Sheet  sh{.cols = a.cols, .zoom = a.zoom};
        scenario(argv[2], r, sh);
        sh.save(argv[3]);
        std::printf("%s\n", r.eng.debug().c_str());
        return 0;
    }

    if (MODE == "demo" && argc >= 6) {
        Args a = parse(argc, argv, 6);
        return showcaseDemo(argv[2], std::stoi(argv[3]), std::stoi(argv[4]), argv[5], a.set);
    }
    if (MODE == "gallery" && argc >= 3) {
        Args a = parse(argc, argv, 3);
        return showcaseGallery(argv[2], a.set, a.frames);
    }

    if (MODE == "bench") {
        Args   a = parse(argc, argv, 2);
        Runner r(a.set);
        r.run(1.F);
        std::vector<uint8_t> f(static_cast<size_t>(r.eng.pixelSize()) * r.eng.pixelSize() * 4);
        auto                 t0 = std::chrono::steady_clock::now();
        int                  n  = 0;
        for (; n < 1200; ++n) {
            const double T = n / 144.0;
            FrameInput   in;
            in.dt    = 1.F / 144.F;
            if (!a.idle)
                in.moved = {static_cast<float>(std::cos(T * 3) * 6.0), static_cast<float>(std::sin(T * 3) * 6.0)};
            if (a.idle) {
            } else if (n % 70 == 0)
                in.events.push_back({.kind = Ev::PRESS});
            if (n % 70 == 10)
                in.events.push_back({.kind = Ev::RELEASE});
            r.eng.step(in);
            r.eng.render(f.data(), r.eng.pixelSize() * 4);
        }
        const double MS = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("%d frames, %.3f ms/frame (moving + clicking), P=%d\n%s\n", n, MS / n, r.eng.pixelSize(), r.eng.debug().c_str());
        return 0;
    }

    if (MODE == "export" && argc >= 3) {
        Args              a   = parse(argc, argv, 3);
        const std::string OUT = argv[2];
        std::filesystem::create_directories(OUT);
        {
            std::ofstream names(OUT + "/names.txt");
            for (auto const& [n, sh] : allShapeNames())
                names << n << " " << shapeName(sh) << "\n";
        }
        std::ofstream meta(OUT + "/meta.txt");
        const Settings s = loopSettings(a.set);
        for (int si = 0; si < static_cast<int>(Shape::COUNT); ++si) {
            Runner r(s);
            r.fps   = a.fps;
            r.shape = static_cast<Shape>(si);
            r.run(1.F / a.fps); // settles the shape (no reveal sweep: no IGNITE)
            // run whole loops so the hover fade-in has finished, then record one LOOP
            r.run(LOOP);
            const int   P   = r.eng.pixelSize();
            const V2    H   = r.eng.hotspot();
            const char* nm  = shapeName(r.shape);
            std::filesystem::create_directories(OUT + "/" + nm);
            for (int i = 0; i < a.frames; ++i) {
                auto f = r.frame();
                std::ofstream o(OUT + "/" + nm + "/" + std::format("{:03d}", i) + ".bgra", std::ios::binary);
                o.write(reinterpret_cast<const char*>(f.data()), static_cast<long>(f.size()));
                r.run(LOOP / a.frames);
            }
            meta << nm << " " << P << " " << r.eng.logicalSize() << " " << H.x * a.set.scale << " " << H.y * a.set.scale << " " << a.frames << " "
                 << static_cast<int>(std::lround(LOOP * 1000.0 / a.frames)) << "\n";
        }
        return 0;
    }
    std::fprintf(stderr, "bad arguments\n");
    return 2;
}
