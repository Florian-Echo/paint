#include <algorithm>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

// Process owns its own STL objects. No std types, exceptions or heap ownership cross ABI.
#define EXPORT extern "C" __attribute__((visibility("default")))
EXPORT unsigned paint_cpp_abi() noexcept { return 1; }

// Returns 0 on success, -1 for invalid input, -2 if output capacity is insufficient,
// -3 for unexpected internal failures. On failure, caller-owned output is unchanged.
EXPORT int paint_cpp_transform(const unsigned char* input, std::size_t count,
                               char* output, std::size_t capacity) noexcept {
    try {
        if (!input || !count || count > 4096 || !output)
            throw std::invalid_argument("invalid input");
        std::vector<unsigned char> values(input, input + count);
        std::sort(values.begin(), values.end());
        std::string result("PT3-test:");
        for (std::size_t i = 0; i < values.size();) {
            std::size_t j = i + 1;
            while (j < values.size() && values[j] == values[i]) ++j;
            result += std::to_string(unsigned(values[i]));
            result += '=';
            result += std::to_string(j - i);
            result += ';';
            i = j;
        }
        if (result.size() >= capacity) return -2;
        std::memcpy(output, result.c_str(), result.size()+1);
        return 0;
    } catch (const std::invalid_argument&) {
        return -1;
    } catch (...) {
        return -3;
    }
}
