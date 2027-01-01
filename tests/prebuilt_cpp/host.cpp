#include <cstddef>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
using Abi = unsigned (*)() noexcept;
using Transform = int (*)(const unsigned char*, std::size_t, char*, std::size_t) noexcept;
#ifdef PAINT_CPP_STATIC
extern "C" unsigned paint_cpp_abi() noexcept;
extern "C" int paint_cpp_transform(const unsigned char*, std::size_t, char*, std::size_t) noexcept;
#endif

int check(Abi abi, Transform transform) {
    if (!abi || !transform || abi() != 1) return 1;
    unsigned char data[] = "BBAACCCDDDDZZZZZx";
    const char* expected = "PT3-test:65=2;66=2;67=3;68=4;90=5;120=1;";
    char output[128] = {};
    if (transform(data,sizeof(data)-1,output,sizeof(output))!=0 ||
        std::strcmp(output,expected)!=0) {
        std::printf("DATA FAIL output=%s\n",output); return 2;
    }
    std::printf("STL_DATA PASS %s\n", output);
    // Exercise allocation, sorting, long strings, and repeated calls.
    unsigned char big[2048];
    for (std::size_t i=0;i<sizeof(big);++i) big[i]=i%2 ? 'X' : 'Y';
    for (int i=0;i<64;++i) {
        if (transform(big,sizeof(big),output,sizeof(output))!=0 ||
            std::strcmp(output,"PT3-test:88=1024;89=1024;")!=0) return 3;
    }
    std::puts("ALLOC_REPEAT PASS");
    std::strcpy(output,"unchanged");
    if (transform(data,sizeof(data)-1,output,4)!=-2 ||
        std::strcmp(output,"unchanged")!=0) return 4;
    if (transform(nullptr,0,output,sizeof(output))!=-1 ||
        std::strcmp(output,"unchanged")!=0) return 5;
    std::puts("BUFFER_AND_EXCEPTION PASS");
    return 0;
}
int main(int argc, char** argv) {
#ifdef PAINT_CPP_STATIC
    (void)argc; (void)argv;
    const int rc=check(paint_cpp_abi,paint_cpp_transform);
    std::puts(rc?"CPP_STATIC FAIL":"CPP_STATIC PASS"); return rc;
#else
    if (argc!=2) { std::puts("Usage: host <absolute-test-module.so>"); return 2; }
    std::puts("CPP_SHARED Not loaded");
    for (int i=0;i<2;++i) {
        auto handle=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
        if (!handle) { const char* e=dlerror(); std::printf("DLOPEN FAIL %s\n",e?e:"unknown"); return 6; }
        auto abi=reinterpret_cast<Abi>(dlsym(handle,"paint_cpp_abi"));
        auto transform=reinterpret_cast<Transform>(dlsym(handle,"paint_cpp_transform"));
        const int rc=check(abi,transform);
        const int close_rc=dlclose(handle);
        if (rc || close_rc) { std::puts("CPP_SHARED FAIL"); return rc?rc:7; }
        std::printf("CPP_SHARED cycle=%d PASS\n",i+1);
    }
    std::puts("CPP_SHARED PASS");return 0;
#endif
}
