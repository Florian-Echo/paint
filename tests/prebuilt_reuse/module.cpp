#include <array>
#include <cstddef>
#include <cstdint>

// Stable C ABI: no STL objects, allocation ownership, or C++ exceptions cross it.
extern "C" __attribute__((visibility("default"))) unsigned paint_reuse_abi() { return 1; }
extern "C" __attribute__((visibility("default"))) std::uint32_t paint_reuse_crc32(const unsigned char* input, std::size_t size) {
    static constexpr auto table = [] {
        std::array<std::uint32_t, 256> values{};
        for (unsigned i = 0; i < 256; ++i) {
            std::uint32_t v = i;
            for (int bit = 0; bit < 8; ++bit)
                v = (v >> 1) ^ ((v & 1) ? 0xedb88320u : 0u);
            values[i] = v;
        }
        return values;
    }();
    std::uint32_t value = 0xffffffffu;
    for (std::size_t i = 0; i < size; ++i)
        value = table[(value ^ input[i]) & 255u] ^ (value >> 8);
    return value ^ 0xffffffffu;
}
