#ifndef RGB_ENCODER_H
#define RGB_ENCODER_H

#include <expected>
#include "rgb_image.hpp"
#include "image_reader.hpp"
#include "../error/error.hpp"

namespace Image {
    class RgbEncoder final {
        public:
            explicit RgbEncoder(const ByteImage& byteImage);

            std::expected<RgbImage, Error::Error> encode() const;

        private:
            ByteImage _byteImage;

            std::expected<void, Error::Error> validateByteImage() const;
    };
}

#endif
