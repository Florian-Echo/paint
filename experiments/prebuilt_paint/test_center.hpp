#pragma once
// Paint development-only in-app Test Center — SDL-free core.
//
// Compiled only when PAINT_ENABLE_TEST_CENTER=ON (see CMakeLists.txt). The
// core has no SDL dependency so it can run headlessly (before SDL_Init, via
// the `--test-center` console path) and on the GUI's worker thread without
// touching SDL rendering/event APIs from that thread. Every check calls real
// production code (hp5/hp8/hp16) with small deterministic in-memory fixtures;
// no artwork, autosave, favorites, or user files are read or written.
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace paint {
namespace tc {

enum class Status { Pass, Fail, Skip, NotRun };

struct Result {
    std::string module;  // "codec" | "project" | "animation" | "startup" | "device"
    std::string name;    // short stable test id
    std::string expect;  // expected behaviour
    std::string actual;  // observed behaviour
    Status status = Status::NotRun;
    double ms = 0.0;     // wall time for this single check
    std::string detail;  // failure reason or skip / not-run justification
};

struct Report {
    std::string buildId;
    std::string platform;
    std::string mode;     // "fresh-process" | "in-app"
    double totalMs = 0.0;
    std::vector<Result> results;
    int pass() const;
    int fail() const;
    int skip() const;
    int notRun() const;
    std::string toText() const;  // copyable / printable report
};

using ProgressFn = std::function<void(Result&&, std::size_t index, std::size_t total)>;
using CancelFn = std::function<bool()>;

// Runs the suite. `out` header fields (buildId/platform/mode) are read and
// preserved; results and totalMs are (re)filled. `onlyModule` empty means run
// every module, otherwise run just that module. `freshProcess` must be true
// only in a brand-new process that has not yet used the codec (cold-state
// checks are valid then). `progress` is invoked from the calling thread after
// each result is finalized. `cancel` is polled between checks; on cancel the
// remaining checks are recorded as NotRun and the run returns.
void runSuite(Report& out, bool freshProcess, const std::string& onlyModule,
              ProgressFn progress, CancelFn cancel);

// Headless fresh-process runner: builds a report, prints it to stdout, and
// returns the number of failing checks (0 on success), capped to 254.
int runConsole();

// Identifiers for the report header (compiler/target/git are compile-time).
std::string buildId();
std::string platformName();

}  // namespace tc
}  // namespace paint
