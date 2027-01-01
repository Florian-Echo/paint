// Freestanding Android ARM64 test module. No Android runtime, STL or libc dependency.
// C ABI is identical to prebuilt_reuse, independent of compiler versions.
typedef __SIZE_TYPE__ paint_size;
__attribute__((visibility("default"))) unsigned paint_reuse_abi(void) { return 1; }
__attribute__((visibility("default"))) unsigned paint_reuse_crc32(const unsigned char* input, paint_size size) {
    unsigned value = 0xffffffffu;
    for (paint_size i = 0; i < size; ++i) {
        value ^= input[i];
        for (int bit = 0; bit < 8; ++bit) {
            unsigned mask = 0u - (value & 1u);
            value = (value >> 1) ^ (0xedb88320u & mask);
        }
    }
    return value ^ 0xffffffffu;
}
