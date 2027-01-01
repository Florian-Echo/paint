// Optional, independently built codec module. No SDL or C++ object crosses its ABI.
#include <array>
#include <cstdint>
#include <cstddef>
#if defined(_WIN32)
#define PAINT_EXPORT __declspec(dllexport)
#else
#define PAINT_EXPORT __attribute__((visibility("default")))
#endif
extern "C" PAINT_EXPORT unsigned paint_codec_abi(){return 1;}
extern "C" PAINT_EXPORT uint32_t paint_codec_crc32(const unsigned char* bytes,size_t size){
    static const auto table=[](){
        std::array<uint32_t,256> a{};
        for(unsigned i=0;i<256;i++){
            uint32_t v=i;
            for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0);
            a[i]=v;
        }
        return a;
    }();
    uint32_t value=~uint32_t(0);
    for(size_t i=0;i<size;i++)value=table[(value^bytes[i])&255]^(value>>8);
    return ~value;
}
