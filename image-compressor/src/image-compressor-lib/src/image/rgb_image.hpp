#ifndef RGB_IMAGE_H
#define RGB_IMAGE_H

#include <cstdint>

namespace Image {
    struct RgbImage final {
        const uint8_t* pixels = nullptr;
        int32_t width = 0;
        int32_t height = 0;
        int32_t channelsPerPixel = 0;
    };
}

#endif
