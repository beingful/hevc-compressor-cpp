#ifndef RGB_DECODER_H
#define RGB_DECODER_H

#include <expected>
#include <string>
#include <vector>
#include "rgb_image.hpp"
#include "image_reader.hpp"
#include "../error/error.hpp"

namespace Image {
    class RgbDecoder final {
        public:
            explicit RgbDecoder(const RgbImage& image, const std::string& extension = ".ppm");

            std::expected<ByteImage, Error::Error> decode() const;

        private:
            RgbImage _image;
            std::string _extension;
            uint32_t _workerCount;

            std::expected<void, Error::Error> validateImage() const;
            std::string buildHeader() const;
            void encodePixelsParallel(ByteImage& byteImage, size_t headerSize) const;
            void processPixel(size_t pixelIndex, ByteImage& byteImage, size_t headerSize) const;
    };
}

#endif
