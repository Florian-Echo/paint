#include "test_center.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <iostream>

#include "hp5.hpp"
#include "hp8.hpp"
#include "hp16.hpp"

namespace paint {
namespace tc {

using Clock = std::chrono::steady_clock;

std::string buildId() {
#ifdef PAINT_TEST_GIT_HEAD
    return PAINT_TEST_GIT_HEAD;
#else
    return "unknown";
#endif
}

std::string platformName() {
    std::string s;
#if defined(__ANDROID__)
    s = "Android/ARM64";
#elif defined(_WIN32)
    s = "Windows";
#else
    s = "Desktop";
#endif
#if defined(__clang__)
    s += " Clang " __clang_version__;
#elif defined(__GNUC__)
    s += " GCC " __VERSION__;
#else
    s += " unknown-compiler";
#endif
    return s;
}

namespace {

const char* statusName(Status s) {
    switch (s) {
        case Status::Pass: return "PASS";
        case Status::Fail: return "FAIL";
        case Status::Skip: return "SKIP";
        case Status::NotRun: return "NOT RUN";
    }
    return "?";
}

// Small deterministic fixture. The single semi-transparent pixel forces the
// RGBA PNG path; the rest is a non-trivial gradient so the filters do work.
Image makeFixture(int w = 48, int h = 32) {
    Image im(w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            unsigned r = (unsigned)(x * 17 + y * 31) & 255u;
            unsigned g = (unsigned)(x * 11 + y * 47) & 255u;
            unsigned b = (unsigned)(x * 3 + y * 71) & 255u;
            im.at(x, y) = 0xff000000u | (r << 16) | (g << 8) | b;
        }
    im.at(0, 0) = 0x88331155u;
    im.at(w - 1, h - 1) = 0xff124567u;
    return im;
}

// Two raster layers with deterministic, different content and a transparent
// pixel on the upper layer so the composite path is exercised.
Canvas makeProjectFixture() {
    Canvas c(Image(40, 30));
    for (int y = 0; y < 30; y++)
        for (int x = 0; x < 40; x++) {
            unsigned r = (unsigned)(x * 13 + y * 7) & 255u;
            unsigned g = (unsigned)(x * 5 + y * 19) & 255u;
            unsigned b = (unsigned)(x * 23 + y * 3) & 255u;
            c.im.at(x, y) = 0xff000000u | (r << 16) | (g << 8) | b;
        }
    c.insert(false);  // second raster layer, active and transparent at first
    for (int y = 0; y < 30; y++)
        for (int x = 0; x < 40; x++) {
            unsigned r = (unsigned)(x * 29 + y * 11) & 255u;
            unsigned g = (unsigned)(x * 7 + y * 41) & 255u;
            unsigned b = (unsigned)(x * 3 + y * 59) & 255u;
            c.im.at(x, y) = 0xff000000u | (r << 16) | (g << 8) | b;
        }
    c.im.at(20, 15) = 0x00000000u;  // fully transparent on the upper layer
    c.select(0);
    return c;
}

// A test item. `fn` fills the Result's status/actual/detail; ms is added by
// the runner.
struct Item {
    std::string module;
    std::string name;
    std::string expect;
    std::function<void(Result&)> fn;
};

void runItems(Report& out, bool freshProcess, const std::string& onlyModule,
              ProgressFn progress, CancelFn cancel) {
    // Header is filled by the caller; keep it.
    std::vector<Item> items;
    int zlibStateBeforePng = compressionState();

    // ---- codec ----
    items.push_back({"codec", "crc32-builtin",
        "built-in CRC32(\"123456789\") == 0xcbf43926 (fallback path)",
        [](Result& r) {
            unsigned v = crc(std::string("123456789"), 0, 9);
            char buf[64];
            snprintf(buf, sizeof buf, "0x%08x", v);
            r.actual = buf;
            if (v == 0xcbf43926u) r.status = Status::Pass;
            else { r.status = Status::Fail; r.detail = "CRC32 mismatch"; }
        }});

    items.push_back({"codec", "zlib-cold",
        "compressionState()==0 before any compression in a fresh process",
        [freshProcess](Result& r) {
            int s = compressionState();
            r.actual = std::string("state=") + char('0' + s);
            if (!freshProcess) {
                r.status = Status::Skip;
                r.detail = "in-app process may already have used zlib; run --test-center for cold state";
                return;
            }
            if (s == 0) r.status = Status::Pass;
            else { r.status = Status::Fail; r.detail = "expected untouched (0)"; }
        }});

    items.push_back({"codec", "png-roundtrip",
        "png(unpng(fixture)) reproduces every pixel; zlib loads on first use",
        [freshProcess, zlibStateBeforePng](Result& r) {
            Image src = makeFixture();
            Image out(1, 1);
            std::string bytes = png(src);
            int after = compressionState();
            if (bytes.empty()) {
                if (after == 2) {
                    r.status = Status::Skip;
                    r.actual = "png returned empty; zlib unavailable";
                    r.detail = "no zlib1.dll / libz.so found at runtime";
                } else {
                    r.status = Status::Fail;
                    r.actual = "png returned empty (state=" + std::to_string(after) + ")";
                    r.detail = "encode failed while zlib reported available";
                }
                return;
            }
            bool ok = unpng(bytes, out);
            char buf[96];
            snprintf(buf, sizeof buf, "encode %zu bytes; state %d->%d; decode %s",
                     bytes.size(), zlibStateBeforePng, after, ok ? "ok" : "failed");
            r.actual = buf;
            if (!ok) { r.status = Status::Fail; r.detail = "PNG decode failed"; return; }
            if (out.w != src.w || out.h != src.h || out.p != src.p) {
                r.status = Status::Fail;
                r.detail = "pixel or dimension mismatch";
                return;
            }
            r.status = Status::Pass;
            if (freshProcess && zlibStateBeforePng == 0 && after == 1)
                r.detail = "lazy load confirmed (0 -> 1)";
        }});

    items.push_back({"codec", "png-corrupt-reject",
        "unpng(garbage) returns false without crashing",
        [](Result& r) {
            Image out(1, 1);
            bool ok = unpng(std::string("not a png at all"), out);
            r.actual = ok ? "accepted" : "rejected";
            r.status = ok ? Status::Fail : Status::Pass;
        }});

    items.push_back({"codec", "im1-roundtrip",
        "encode()/decode() reproduces pixels and brush",
        [](Result& r) {
            if (compressionState() == 2) {
                r.status = Status::Skip; r.actual = "zlib unavailable";
                r.detail = "IM1 embeds a PNG payload; needs zlib"; return;
            }
            Image src = makeFixture(40, 30);
            Brush in; in.ink = 0xff556677u; in.radius = 5; in.alpha = 200;
            std::string code = encode(src, &in);
            Image out(1, 1); Brush br;
            bool ok = !code.empty() && decode(code, out, br);
            r.actual = ok ? "decoded" : "decode failed";
            if (!ok) { r.status = Status::Fail; r.detail = "IM1 round-trip failed"; return; }
            if (out.p != src.p || out.w != src.w || out.h != src.h) {
                r.status = Status::Fail; r.detail = "pixel mismatch"; return;
            }
            if (br.ink != in.ink || br.radius != in.radius || br.alpha != in.alpha) {
                r.status = Status::Fail; r.detail = "brush not preserved"; return;
            }
            r.status = Status::Pass;
        }});

    items.push_back({"codec", "im1-corrupt-reject",
        "decode(garbage) returns false",
        [](Result& r) {
            Image out(1, 1); Brush br;
            bool ok = decode(std::string("IM1:broken"), out, br);
            r.actual = ok ? "accepted" : "rejected";
            r.status = ok ? Status::Fail : Status::Pass;
        }});

    // ---- project ----
    items.push_back({"project", "pt3-roundtrip",
        "projectCode()/loadProject() reproduce flattened pixels and layer count",
        [](Result& r) {
            if (compressionState() == 2) {
                r.status = Status::Skip; r.actual = "zlib unavailable";
                r.detail = "PT3 raster layers embed PNG payloads; needs zlib"; return;
            }
            Canvas before = makeProjectFixture();
            Brush br; br.ink = 0xff334455u; br.radius = 4; br.alpha = 255;
            std::string code = projectCode(before, br);
            Canvas after(Image(1, 1)); Brush br2;
            bool ok = !code.empty() && loadProject(code, after, br2);
            r.actual = ok ? ("layers " + std::to_string(after.layers.size())) : "load failed";
            if (!ok) { r.status = Status::Fail; r.detail = "PT3 round-trip failed"; return; }
            if (after.layers.size() != before.layers.size()) {
                r.status = Status::Fail; r.detail = "layer count changed"; return;
            }
            if (after.flatten().p != before.flatten().p) {
                r.status = Status::Fail; r.detail = "flattened pixels differ"; return;
            }
            r.status = Status::Pass;
        }});

    items.push_back({"project", "pt3-checksum-reject",
        "valid fixture loads, then a mutated checksum must be rejected",
        [](Result& r) {
            if (compressionState() == 2) {
                r.status = Status::Skip;
                r.actual = "zlib unavailable";
                r.detail = "PT3 raster layers need zlib to build a valid fixture";
                return;
            }
            Canvas c = makeProjectFixture(); Brush br;
            std::string code = projectCode(c, br);
            if (code.empty()) {
                r.status = Status::Skip;
                r.actual = "fixture build returned empty";
                r.detail = "could not build a valid PT3 fixture (codec unavailable); cannot verify checksum rejection";
                return;
            }
            // Baseline first: the unmutated code must load, proving the fixture
            // is valid and non-empty before we claim the negative case.
            Canvas base(Image(1, 1)); Brush b0;
            if (!loadProject(code, base, b0)) {
                r.status = Status::Fail;
                r.actual = "valid fixture failed to load";
                r.detail = "baseline load failed before checksum mutation";
                return;
            }
            code.back() = code.back() == '0' ? '1' : '0';
            Canvas after(Image(1, 1)); Brush br2;
            bool ok = loadProject(code, after, br2);
            r.actual = ok ? "accepted" : "rejected";
            r.status = ok ? Status::Fail : Status::Pass;
        }});

    items.push_back({"project", "pt3-oversize-reject",
        "input larger than projectMax is rejected",
        [](Result& r) {
            std::string big(projectMax + 1, 'x');
            Canvas after(Image(1, 1)); Brush br;
            bool ok = loadProject(big, after, br);
            r.actual = ok ? "accepted" : "rejected";
            r.status = ok ? Status::Fail : Status::Pass;
        }});

    // ---- animation (geometry/time logic only; no SDL drawing) ----
    items.push_back({"animation", "anim-path-invariants",
        "design(): draw/loop paths positive, junction in [0,1], clock normalized+monotonic",
        [](Result& r) {
            const loader::Design& d = loader::design();
            bool ok = d.draw.total > 0 && d.loop.total > 0;
            ok = ok && d.junction >= 0.0 && d.junction <= 1.0;
            ok = ok && d.clock.size() >= 2 && d.clock.front() == 0.0 && d.clock.back() == 1.0;
            for (size_t i = 1; ok && i < d.clock.size(); i++)
                ok = d.clock[i] >= d.clock[i - 1];
            r.actual = ok ? "invariants hold" : "invariant broken";
            r.status = ok ? Status::Pass : Status::Fail;
        }});

    items.push_back({"animation", "anim-frame-timing",
        "frame(0)==0 draw, frame(1850) drawProgress==1, variant fields bounded",
        [](Result& r) {
            loader::Frame f0 = loader::frame(0, 0);
            loader::Frame f1 = loader::frame(1850, 0);
            loader::Frame fv = loader::frame(3000, 1);
            bool ok = std::abs(f0.drawProgress - 0.0) < 1e-9;
            ok = ok && std::abs(f1.drawProgress - 1.0) < 1e-9;
            ok = ok && fv.head >= 0.0 && fv.head <= 1.0;
            ok = ok && fv.tail >= 0.0 && fv.tail <= 1.0;
            ok = ok && fv.effect >= 0.0 && fv.effect <= 1.0;
            r.actual = ok ? "timing bounded" : "timing out of range";
            r.status = ok ? Status::Pass : Status::Fail;
        }});

    items.push_back({"animation", "anim-rotate-identity",
        "rotate(p,6)==p and rotate(rotate(p,i),-i)==p (6-fold symmetry)",
        [](Result& r) {
            loader::Vec p{3.5, -2.25};
            loader::Vec r6 = loader::rotate(p, 6);
            loader::Vec back = loader::rotate(loader::rotate(p, 2), -2);
            auto near = [](double a, double b) { return std::abs(a - b) < 1e-9; };
            bool ok = near(r6.x, p.x) && near(r6.y, p.y);
            ok = ok && near(back.x, p.x) && near(back.y, p.y);
            r.actual = ok ? "symmetry holds" : "symmetry broken";
            r.status = ok ? Status::Pass : Status::Fail;
        }});

    items.push_back({"animation", "anim-smoke-finite",
        "frame() stays finite across a 0..6000 ms sweep (both variants)",
        [](Result& r) {
            bool ok = true;
            for (double t = 0; t <= 6000.0 && ok; t += 250.0) {
                loader::Frame a = loader::frame(t, 0);
                loader::Frame b = loader::frame(t, 1);
                double v[] = {a.drawProgress, a.scale, a.base, a.head, a.tail, a.effect,
                              b.drawProgress, b.scale, b.base, b.head, b.tail, b.effect};
                for (double x : v) ok = ok && std::isfinite(x);
            }
            r.actual = ok ? "all finite" : "non-finite value found";
            r.status = ok ? Status::Pass : Status::Fail;
        }});

    // ---- startup / device: honest gaps that the in-process core cannot prove ----
    items.push_back({"startup", "boot-in-process",
        "program-entry -> first-frame timing recorded (PAINT_BOOT_MS)",
        [freshProcess](Result& r) {
            r.status = Status::NotRun;
            r.actual = freshProcess ? "console runner has no window/first frame"
                                    : "reported by the Files panel, not by this core";
            r.detail = "in-process Boot is recorded by the GUI (bootMs), not assertable here";
        }});

    items.push_back({"startup", "first-run-external",
        "click-Run -> first canvas total (configure/compile/link/package/launch)",
        [](Result& r) {
            r.status = Status::NotRun;
            r.actual = "not measurable from inside the app";
            r.detail = "requires external IDE/terminal timing (separate Flash scope)";
        }});

    items.push_back({"device", "physical-touch",
        "multi-touch pinch/stroke feel and pressure behaviour",
        [](Result& r) {
            r.status = Status::Skip;
            r.actual = "not automatable";
            r.detail = "requires physical multi-touch on the tablet";
        }});

    items.push_back({"device", "gpu-visual",
        "visual correctness / GPU compositing / animation frame rate",
        [](Result& r) {
            r.status = Status::Skip;
            r.actual = "not automatable";
            r.detail = "requires device GPU and human visual inspection";
        }});

    items.push_back({"device", "codec-module-load",
        "optional libpaint_codec dynamic module ABI/CRC self-check",
        [](Result& r) {
            r.status = Status::NotRun;
            r.actual = "module load path is exercised by the save/open task flow";
            r.detail = "dynamic module uses the SDL load path and a background task";
        }});

    // ---- run ----
    out.results.clear();
    out.totalMs = 0.0;
    const auto began = Clock::now();
    std::size_t index = 0;
    std::size_t total = 0;
    for (const Item& it : items) total += (onlyModule.empty() || it.module == onlyModule) ? 1 : 0;

    for (const Item& it : items) {
        if (!onlyModule.empty() && it.module != onlyModule) continue;
        if (cancel && cancel()) {
            Result r;
            r.module = it.module; r.name = it.name; r.expect = it.expect;
            r.status = Status::NotRun; r.actual = "cancelled";
            r.detail = "run cancelled";
            out.results.push_back(r);
            if (progress) progress(std::move(r), ++index, total);
            continue;
        }
        Result r;
        r.module = it.module; r.name = it.name; r.expect = it.expect;
        auto t0 = Clock::now();
        try {
            it.fn(r);
        } catch (const std::bad_alloc&) {
            r.status = Status::Fail; r.actual = "std::bad_alloc"; r.detail = "out of memory";
        } catch (const std::exception& e) {
            r.status = Status::Fail; r.actual = "exception"; r.detail = e.what();
        } catch (...) {
            r.status = Status::Fail; r.actual = "unknown exception"; r.detail = "";
        }
        r.ms = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
        out.results.push_back(r);
        if (progress) progress(Result(r), ++index, total);
    }
    out.totalMs = std::chrono::duration<double, std::milli>(Clock::now() - began).count();
}

}  // namespace

int Report::pass() const { int n = 0; for (const auto& r : results) if (r.status == Status::Pass) ++n; return n; }
int Report::fail() const { int n = 0; for (const auto& r : results) if (r.status == Status::Fail) ++n; return n; }
int Report::skip() const { int n = 0; for (const auto& r : results) if (r.status == Status::Skip) ++n; return n; }
int Report::notRun() const { int n = 0; for (const auto& r : results) if (r.status == Status::NotRun) ++n; return n; }

std::string Report::toText() const {
    std::string s;
    s += "Paint Test Center report\n";
    s += "build: " + buildId + "  platform: " + platform + "  mode: " + mode + "\n";
    char buf[160];
    snprintf(buf, sizeof buf, "summary: %d pass / %d fail / %d skip / %d not-run  total %.1f ms\n",
             pass(), fail(), skip(), notRun(), totalMs);
    s += buf;
    for (const auto& r : results) {
        snprintf(buf, sizeof buf, "[%s] %s/%s  %.1f ms\n",
                 statusName(r.status), r.module.c_str(), r.name.c_str(), r.ms);
        s += buf;
        if (!r.expect.empty()) s += "   expect: " + r.expect + "\n";
        if (!r.actual.empty()) s += "   actual: " + r.actual + "\n";
        if (!r.detail.empty()) s += "   note:   " + r.detail + "\n";
    }
    return s;
}

void runSuite(Report& out, bool freshProcess, const std::string& onlyModule,
              ProgressFn progress, CancelFn cancel) {
    runItems(out, freshProcess, onlyModule, std::move(progress), std::move(cancel));
}

int runConsole() {
    Report out;
    out.buildId = buildId();
    out.platform = platformName();
    out.mode = "fresh-process";
    runSuite(out, true, "", nullptr, nullptr);
    std::cout << out.toText() << std::flush;
    int f = out.fail();
    return f > 254 ? 254 : f;
}

}  // namespace tc
}  // namespace paint
