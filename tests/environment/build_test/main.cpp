#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <new>
#include <vector>
int paint_env_answer(int);
using Clock = std::chrono::steady_clock;
int main() {
    const int answer = paint_env_answer(20);
    std::printf("BUILD_FIXTURE %s answer=%d expected=41\n", answer == 41 ? "PASS" : "FAIL", answer);
    // ~20 MiB, 4 layers + destination; never scale to installed RAM.
    constexpr size_t n = 1024u * 1024u;
    try {
        auto start = Clock::now();
        std::vector<uint32_t> out(n);
        std::vector<std::vector<uint32_t>> layers(4);
        for (unsigned l=0; l<layers.size(); ++l) {
            layers[l].resize(n);
            for (size_t i=0;i<n;++i)
                layers[l][i] = 0xff000000u | (uint32_t(i*101u+l*77u)&0xffffffu);
        }
        auto init = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        start = Clock::now();
        uint64_t checksum=0;
        unsigned rounds=0;
        do {
            for (size_t i=0;i<n;++i) {
                unsigned r=0,g=0,b=0;
                for (unsigned l=0;l<4;++l) {
                    uint32_t p=layers[l][(i+rounds)%n];
                    r=(r+((p>>16)&255u))/2; g=(g+((p>>8)&255u))/2; b=(b+(p&255u))/2;
                }
                out[i]=0xff000000u|(r<<16)|(g<<8)|b;
            }
            // Read all results to prevent dead-store elimination.
            for (auto p:out) checksum+=p;
            ++rounds;
        } while(rounds<8 && Clock::now()-start<std::chrono::seconds(1));
        auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        std::printf("CPU_BLEND PASS memory_mib=20 layers=4 size=1024x1024 rounds=%u init_ms=%.3f total_ms=%.3f ms_per_round=%.3f checksum=%llu\n",
            rounds,init,elapsed,elapsed/rounds,(unsigned long long)checksum);
    } catch(const std::bad_alloc&) {
        std::puts("CPU_BLEND FAIL allocation (20 MiB target)");
        return 2;
    }
    return answer==41 ? 0 : 1;
}
