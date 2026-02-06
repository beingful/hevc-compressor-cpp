#ifndef HEVC_DECODER_H
#define HEVC_DECODER_H

#include <cstdint>
#include <expected>
#include <functional>
#include <vector>
#include "i420_image.hpp"
#include "../error/error.hpp"

struct de265_image;

namespace Image {
    struct DecoderSettings final {
        int32_t workerCount = 0;
    };

    class HevcDecoder final {
        public:
            explicit HevcDecoder(const DecoderSettings& settings);

            std::expected<std::reference_wrapper<I420Image>, Error::Error> decode(const std::vector<uint8_t>& hevcBytes);

        private:
            DecoderSettings _settings;
            I420Image _decodedImage;

            std::expected<void, Error::Error> validateBitstream(const std::vector<uint8_t>& hevcBytes) const;
            std::expected<void, Error::Error> copyDecodedPictureToI420(const struct de265_image* decodedPicture);

            void copyLumaPlaneParallel(
                const uint8_t* sourcePlane,
                int32_t sourceStride,
                I420Image& target
            ) const;

            void copyChromaPlanesParallel(
                const uint8_t* sourceUPlane,
                int32_t sourceUStride,
                const uint8_t* sourceVPlane,
                int32_t sourceVStride,
                I420Image& target
            ) const;
    };
}

#endif
