#pragma once

#include <string>
#include <cstdint>

namespace gpu_hooker {

/**
 * Writes BGRA pixel data to PNG file using Windows Imaging Component (WIC).
 */
class PngWriter {
public:
    PngWriter() = default;

    bool write(const std::string& filepath,
               const uint8_t* bgraPixels,
               uint32_t width,
               uint32_t height,
               uint32_t strideBytes);
};

}
