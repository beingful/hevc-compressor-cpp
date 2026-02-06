#ifndef I420_ENCODER_H
#define I420_ENCODER_H

#include <expected>
#include "rgb_image.hpp"
#include "i420_image.hpp"
#include "../error/error.hpp"

namespace Image {
    class I420Encoder final {
    public:
        explicit I420Encoder(const RgbImage& image);

        std::expected<I420Image, Error::Error> encode() const;

    private:
        RgbImage _image;
        uint32_t _workerCount;

        static constexpr int32_t _byteMin = 0;
        static constexpr int32_t _byteMax = 255;

        static constexpr int32_t _lumaRedCoefficient = 77;
        static constexpr int32_t _lumaGreenCoefficient = 150;
        static constexpr int32_t _lumaBlueCoefficient = 29;
        static constexpr int32_t _lumaShift = 8;

        static constexpr int32_t _chromaURedCoefficient = -43;
        static constexpr int32_t _chromaUGreenCoefficient = -85;
        static constexpr int32_t _chromaUBlueCoefficient = 128;

        static constexpr int32_t _chromaVRedCoefficient = 128;
        static constexpr int32_t _chromaVGreenCoefficient = -107;
        static constexpr int32_t _chromaVBlueCoefficient = -21;

        static constexpr int32_t _chromaShift = 8;
        static constexpr int32_t _chromaBias = 128;

        struct ChromaPixel final {
            uint8_t u = 0;
            uint8_t v = 0;
        };

        std::expected<void, Error::Error> validateImage() const;

        void convertLumaPlaneParallel(std::vector<uint8_t>& yPlane) const;

        void convertChromaPlanesParallel(std::vector<uint8_t>& uPlane, std::vector<uint8_t>& vPlane) const;

        uint8_t processLumaPixel(int32_t pixelIndex) const;

        ChromaPixel processChromaPixel(int32_t chromaX, int32_t chromaY) const;

        uint8_t clampToByte(int32_t value) const;
    };
}

#endif
