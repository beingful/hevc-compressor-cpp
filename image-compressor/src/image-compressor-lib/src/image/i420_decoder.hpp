#ifndef I420_DECODER_H
#define I420_DECODER_H

#include <expected>
#include <vector>
#include "rgb_image.hpp"
#include "i420_image.hpp"
#include "../error/error.hpp"

namespace Image {
    class I420Decoder final {
        public:
            explicit I420Decoder(const I420Image& image);

            std::expected<RgbImage, Error::Error> decode() const;

        private:
            I420Image _image;
            uint32_t _workerCount;

            static constexpr int32_t _byteMin = 0;
            static constexpr int32_t _byteMax = 255;
            static constexpr int32_t _chromaBias = 128;

            static constexpr int32_t _redChromaVCoefficient = 359;
            static constexpr int32_t _greenChromaUCoefficient = 88;
            static constexpr int32_t _greenChromaVCoefficient = 183;
            static constexpr int32_t _blueChromaUCoefficient = 454;
            static constexpr int32_t _chromaShift = 8;

            struct ChromaPixel final {
                int32_t redComponent = 0;
                int32_t greenComponent = 0;
                int32_t blueComponent = 0;
            };

            std::expected<void, Error::Error> validateImage() const;

            void decodeLumaPlaneParallel(uint8_t* rgbPixels) const;
            void decodeChromaPlanesParallel(uint8_t* rgbPixels) const;

            uint8_t processLumaPixel(int32_t pixelX, int32_t pixelY) const;
            ChromaPixel processChromaPixel(int32_t chromaX, int32_t chromaY) const;
            static uint8_t clampToByte(int32_t value);
            void decodeParallel(uint8_t* rgbPixels) const;
    };
}

#endif
