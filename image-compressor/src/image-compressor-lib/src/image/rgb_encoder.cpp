#include "stb_image.h"
#include "rgb_encoder.hpp"
#include "../error/image_error.hpp"

namespace Image {
    RgbEncoder::RgbEncoder(const ByteImage& byteImage)
        : _byteImage(byteImage) {
    }

    std::expected<RgbImage, Error::Error> RgbEncoder::encode() const {
        std::expected<void, Error::Error> validation = validateByteImage();
        if (!validation.has_value()) {
            return std::unexpected(validation.error());
        }

        int width = 0;
        int height = 0;
        int channels = 0;

        stbi_uc* decoded = stbi_load_from_memory(
            reinterpret_cast<const stbi_uc*>(_byteImage.bytes.data()),
            static_cast<int32_t>(_byteImage.bytes.size()),
            &width,
            &height,
            &channels,
            0
        );

        if (decoded == nullptr) {
            return std::unexpected(Error::Error(Error::ImageError::decodeFailed(), __func__));
        }

        RgbImage imageData;
        imageData.pixels = reinterpret_cast<uint8_t*>(decoded);
        imageData.width = width;
        imageData.height = height;
        imageData.channelsPerPixel = channels;

        return imageData;
    }

    std::expected<void, Error::Error> RgbEncoder::validateByteImage() const {
        if (_byteImage.bytes.empty()) {
            return std::unexpected(Error::Error(Error::ImageError::invalidImageData(), __func__));
        }

        return {};
    }
}
