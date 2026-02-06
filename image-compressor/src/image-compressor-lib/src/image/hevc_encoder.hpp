#ifndef HEVC_ENCODER_H
#define HEVC_ENCODER_H

#include <string>
#include <x265.h>
#include "i420_image.hpp"
#include <expected>
#include "../error/error.hpp"

namespace Image {
    struct EncoderSettings final {
        int32_t crf = 28;
        std::string preset = "medium";
        std::string tune = "ssim";
        bool annexB = true;
        bool repeatHeaders = true;
    };

    class HevcEncoder final {
        public:

            explicit HevcEncoder(const EncoderSettings& settings);

            std::expected<std::vector<uint8_t>, Error::Error> encodeToHevcBytes(const I420Image& image) const;

            std::expected<void, Error::Error> encodeToHevcFile(const I420Image& image, const std::string& outputPath) const;

        private:
            EncoderSettings _settings;
            std::expected<void, Error::Error> validateImage(const I420Image& image) const;

            static void appendNalsToVector(
                const x265_nal* nals,
                uint32_t nalCount,
                std::vector<uint8_t>& output
            );

            static std::expected<void, Error::Error> writeBytesToFile(const std::vector<uint8_t>& bytes, const std::string& outputPath);
    };
}

#endif
