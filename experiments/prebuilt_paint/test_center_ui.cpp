#include "test_center_ui.hpp"
#include "test_center.hpp"

#include <atomic>
#include <exception>
#include <mutex>
#include <thread>

namespace paint {
namespace tc {

namespace {

// Single-instance UI state. The worker owns a private Report and publishes
// results to `live` (during the run) and `final` (when done) under `mtx`;
// the main thread only ever reads those snapshots.
struct Ui {
    std::thread worker;
    std::mutex mtx;
    std::vector<Result> live;
    Report final;
    std::atomic<bool> running{false};
    std::atomic<bool> finished{false};
    std::atomic<bool> cancelReq{false};
    bool hasFinal = false;
    int scroll = 0;
    int selected = -1;
    std::string onlyModule;
    std::string clipboardNote;  // visible copy-report result (main-thread only)

    ~Ui() {
        cancelReq.store(true);
        if (worker.joinable()) worker.join();
    }
};

Ui& ui() {
    static Ui u;
    return u;
}

void launch(const std::string& onlyModule) {
    Ui& u = ui();
    if (u.running.load()) return;
    if (u.worker.joinable()) u.worker.join();
    {
        std::lock_guard<std::mutex> g(u.mtx);
        u.live.clear();
        u.final = Report();
        u.hasFinal = false;
        u.selected = -1;
        u.scroll = 0;
    }
    u.onlyModule = onlyModule;
    u.clipboardNote.clear();
    u.cancelReq.store(false);
    u.finished.store(false);
    u.running.store(true);
    try {
        u.worker = std::thread([onlyModule]() {
            Ui& u = ui();
            Report local;
            local.buildId = buildId();
            local.platform = platformName();
            local.mode = "in-app";
            try {
                runSuite(local, false, onlyModule,
                         [&](Result&& r, std::size_t /*index*/, std::size_t /*total*/) {
                             std::lock_guard<std::mutex> g(u.mtx);
                             u.live.push_back(std::move(r));
                         },
                         [&]() { return u.cancelReq.load(); });
            } catch (...) {
                Result r;
                r.module = "device";
                r.name = "runner-exception";
                r.expect = "runSuite completes";
                r.actual = "worker thread threw";
                r.status = Status::Fail;
                r.detail = "run did not complete (recoverable exception)";
                local.results.push_back(std::move(r));
            }
            {
                std::lock_guard<std::mutex> g(u.mtx);
                u.final = std::move(local);
                u.hasFinal = true;
            }
            u.finished.store(true);
            u.running.store(false);
        });
    } catch (const std::exception& e) {
        u.running.store(false);
        u.finished.store(true);
        Report local;
        local.buildId = buildId();
        local.platform = platformName();
        local.mode = "in-app";
        Result r;
        r.module = "device";
        r.name = "thread-launch";
        r.expect = "worker thread starts";
        r.actual = e.what();
        r.status = Status::Fail;
        r.detail = "could not start test worker";
        local.results.push_back(std::move(r));
        {
            std::lock_guard<std::mutex> g(u.mtx);
            u.final = std::move(local);
            u.hasFinal = true;
        }
    }
}

const char* shortStatus(Status s) {
    switch (s) {
        case Status::Pass: return "PASS";
        case Status::Fail: return "FAIL";
        case Status::Skip: return "SKIP";
        case Status::NotRun: return "NOTRUN";
    }
    return "?";
}

Color statusBg(Status s, bool dark) {
    switch (s) {
        case Status::Pass: return dark ? 0xff1d3a2a : 0xffd6ecdc;
        case Status::Fail: return dark ? 0xff4a2026 : 0xfff5d6da;
        case Status::Skip: return dark ? 0xff4a3a1d : 0xfff3e6c6;
        case Status::NotRun: return dark ? 0xff2a303c : 0xffdde3ec;
    }
    return dark ? 0xff2a303c : 0xffdde3ec;
}

void snapshot(std::vector<Result>& out, Report& finalOut, bool& hasFinal) {
    Ui& u = ui();
    std::lock_guard<std::mutex> g(u.mtx);
    out = u.live;
    finalOut = u.final;
    hasFinal = u.hasFinal;
}

}  // namespace

void renderPanel(App& app) {
    Ui& u = ui();
    app.buttons.clear();  // drop the small-menu Close button and any remnants

    std::vector<Result> live;
    Report final;
    bool hasFinal = false;
    snapshot(live, final, hasFinal);
    const std::vector<Result>& shown = hasFinal ? final.results : live;
    const bool running = u.running.load();
    const bool finished = u.finished.load();

    const Color fg = app.fg;
    const bool dark = app.dark;

    // Full-screen panel background.
    app.rect({0, 0, 1200, 720}, dark ? 0xff121b2c : 0xffeef2f9);

    app.label({24, 12, 900, 46}, "Paint Test Center (development build)", fg);
    app.btn(1092, 12, 96, "Close", 63, true, 46);

    int pass = 0, fail = 0, skip = 0, notrun = 0;
    for (const auto& r : shown) {
        switch (r.status) {
            case Status::Pass: ++pass; break;
            case Status::Fail: ++fail; break;
            case Status::Skip: ++skip; break;
            case Status::NotRun: ++notrun; break;
        }
    }
    char summary[160];
    if (running)
        snprintf(summary, sizeof summary, "Running... %d checks done", (int)shown.size());
    else if (hasFinal)
        snprintf(summary, sizeof summary, "%d pass / %d fail / %d skip / %d not-run   %.1f ms total",
                 pass, fail, skip, notrun, final.totalMs);
    else
        snprintf(summary, sizeof summary, "Ready. Choose Run All or a module.");
    std::string summaryText(summary);
    if (!u.clipboardNote.empty()) {
        summaryText += "   |   ";
        summaryText += u.clipboardNote;
    }
    app.label({24, 64, 1160, 30}, summaryText, fg);

    app.btn(24, 104, 180, "Run All", 60, !running, 44);
    app.btn(210, 104, 140, "Codec", 64, !running, 44);
    app.btn(356, 104, 150, "Project", 65, !running, 44);
    app.btn(512, 104, 140, "Anim", 66, !running, 44);
    app.btn(664, 104, 150, "Cancel", 61, running, 44);
    app.btn(820, 104, 190, "Copy report", 62, hasFinal, 44);
    app.btn(1016, 104, 60, "Up", 67, false, 44);
    app.btn(1082, 104, 60, "Down", 68, false, 44);

    // Results list (left) + detail (right).
    const int listY = 160;
    const int rowH = 42;
    const int rows = 12;
    app.label({24, listY - 2, 700, 28}, "Results", fg);
    const int total = (int)shown.size();
    const int maxScroll = total > rows ? total - rows : 0;
    if (u.scroll > maxScroll) u.scroll = maxScroll;
    if (u.scroll < 0) u.scroll = 0;
    for (int i = 0; i < rows; i++) {
        int idx = u.scroll + i;
        int y = listY + 24 + i * rowH;
        if (idx >= total) {
            app.rect({24, y, 700, rowH - 3}, dark ? 0xff1b2536 : 0xffe3e9f2);
            continue;
        }
        const Result& r = shown[idx];
        char title[120];
        snprintf(title, sizeof title, "[%s] %s/%s  %.1f ms", shortStatus(r.status),
                 r.module.c_str(), r.name.c_str(), r.ms);
        app.buttons.push_back({{24, y, 700, rowH - 3}, title, 70 + i,
                               statusBg(r.status, dark),
                               u.selected == idx ? app.accent : fg});
    }

    // Detail box for the selected check.
    app.label({748, listY - 2, 428, 28}, "Detail (tap a result row)", fg);
    app.rect({748, listY + 24, 428, rows * rowH - 3}, dark ? 0xff1b2536 : 0xffe3e9f2);
    if (u.selected >= 0 && u.selected < total) {
        const Result& r = shown[u.selected];
        auto clip = [](const std::string& s, size_t n) {
            return s.size() > n ? s.substr(0, n) + "..." : s;
        };
        app.label({760, listY + 34, 404, 30}, "[" + std::string(shortStatus(r.status)) + "] " +
                      clip(r.module + "/" + r.name, 60), fg);
        app.label({760, listY + 76, 404, 30}, "expect: " + clip(r.expect, 78), fg);
        app.label({760, listY + 118, 404, 30}, "actual: " + clip(r.actual, 78), fg);
        if (!r.detail.empty())
            app.label({760, listY + 160, 404, 30}, "note: " + clip(r.detail, 78), fg);
        app.label({760, listY + 202, 404, 30}, "Full text via Copy report", fg);
    } else {
        app.label({760, listY + 40, 404, 30}, "No check selected", fg);
    }

    // Honest boundary note, always visible.
    app.label({24, 676, 1160, 34},
              "Core checks run here use fixed fixtures and real codec/project/animation code. "
              "Fresh-process, touch, GPU/visual and external IDE timing are SKIP/NOT RUN by design.",
              dark ? 0xff8fa3c2 : 0xff4a5a72);
}

void panelAction(App& app, int id) {
    Ui& u = ui();
    if (id == 63) {  // Close
        app.menu = 0;
        app.refresh = true;
        return;
    }
    if (id == 60) { launch(""); return; }
    if (id == 61) { u.cancelReq.store(true); return; }
    if (id == 62) {  // Copy report
        std::vector<Result> live;
        Report final;
        bool hasFinal = false;
        snapshot(live, final, hasFinal);
        if (!hasFinal) {
            u.clipboardNote = "Copy: no finished report yet";
            return;
        }
        std::string text = final.toText();
        if (text.empty()) {
            u.clipboardNote = "Copy failed: report is empty";
            return;
        }
        if (SDL_SetClipboardText(text.c_str()) == 0) {
            u.clipboardNote = "Report copied to clipboard";
        } else {
            u.clipboardNote = std::string("Clipboard failed: ") + SDL_GetError();
        }
        return;
    }
    if (id == 64) { launch("codec"); return; }
    if (id == 65) { launch("project"); return; }
    if (id == 66) { launch("animation"); return; }
    if (id == 67) { if (u.scroll > 0) --u.scroll; return; }
    if (id == 68) { ++u.scroll; return; }
    if (id >= 70 && id < 70 + 12) {  // row select
        u.selected = u.scroll + (id - 70);
        return;
    }
}

void shutdown() {
    Ui& u = ui();
    u.cancelReq.store(true);
    if (u.worker.joinable()) u.worker.join();
}

}  // namespace tc
}  // namespace paint
