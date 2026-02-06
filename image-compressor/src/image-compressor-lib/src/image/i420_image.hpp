#ifndef I420_IMAGE_H
#define I420_IMAGE_H

#include <cstdint>
#include <vector>

namespace Image {
    struct I420Image final {
        int32_t width = 0;
        int32_t height = 0;
        int32_t channelsPerPixel = 3;
        std::vector<uint8_t> yPlane;
        std::vector<uint8_t> uPlane;
        std::vector<uint8_t> vPlane;
        int32_t yStride = 0;
        int32_t uStride = 0;
        int32_t vStride = 0;
    };
}

#endif
