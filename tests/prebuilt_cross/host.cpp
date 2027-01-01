#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>

extern "C" unsigned paint_reuse_abi();
extern "C" std::uint32_t paint_reuse_crc32(const unsigned char*, std::size_t);
using Abi = unsigned (*)();
using Crc = std::uint32_t (*)(const unsigned char*, std::size_t);

int main(int argc, char** argv) {
    if (argc != 3) { std::puts("Usage: host /absolute/test/module.so present|missing"); return 2; }
    static constexpr unsigned char data[] = "123456789";
    constexpr std::uint32_t expected = 0xcbf43926u;
    const auto linked = paint_reuse_crc32(data, sizeof(data)-1);
    if (paint_reuse_abi() != 1 || linked != expected) { std::puts("STATIC FAIL"); return 3; }
    std::printf("STATIC PASS CRC=%08x\n", static_cast<unsigned>(linked));
    // A normal initial operation requires no dynamic module.
    std::puts("SHARED Not loaded (no dlopen performed)");
    if (std::strcmp(argv[2], "missing") == 0) {
        void* module = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
        if (module) { dlclose(module); std::puts("FALLBACK FAIL unexpected module"); return 4; }
        std::puts("FALLBACK PASS static CRC used");
        return 0;
    }
    for (int cycle = 1; cycle <= 2; ++cycle) {
        void* module = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
        if (!module) { const char* err = dlerror(); std::printf("SHARED FAIL: %s\n",err?err:"unknown"); return 5; }
        dlerror();
        auto abi = reinterpret_cast<Abi>(dlsym(module,"paint_reuse_abi"));
        const char* e = dlerror();
        if (e || !abi || abi()!=1) { dlclose(module); std::puts("ABI FAIL"); return 6; }
        dlerror();
        auto crc = reinterpret_cast<Crc>(dlsym(module,"paint_reuse_crc32"));
        e = dlerror();
        if (e || !crc || crc(data,sizeof(data)-1)!=expected) { dlclose(module); std::puts("CRC FAIL"); return 7; }
        if (dlclose(module)!=0) { std::puts("CLOSE FAIL"); return 8; }
        std::printf("SHARED PASS cycle=%d CRC=%08x\n",cycle,static_cast<unsigned>(expected));
    }
    return 0;
}
