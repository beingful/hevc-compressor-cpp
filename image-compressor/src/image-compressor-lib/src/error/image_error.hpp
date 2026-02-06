#ifndef IMAGE_ERROR_H
#define IMAGE_ERROR_H

#include <system_error>

namespace Error {
    enum class ImageErrorCode : int32_t {
        InvalidImageData = 1,
        UnsupportedChannels = 2,
        DecodeFailed = 3
    };

    class ImageErrorCategory final : public std::error_category {
        public:
            static const ImageErrorCategory& instance() noexcept {
                static ImageErrorCategory category;
                return category;
            }

            const char* name() const noexcept {
                return "image_error";
            }

            std::string message(int condition) const {
                ImageErrorCode code = static_cast<ImageErrorCode>(condition);
                switch (code) {
                    case ImageErrorCode::InvalidImageData:
                        return "invalid image data";
                    case ImageErrorCode::UnsupportedChannels:
                        return "unsupported number of channels in image";
                    case ImageErrorCode::DecodeFailed:
                        return "image decode failed";
                    default:
                        return "unknown image error";
                }
            }

        private:
            ImageErrorCategory() = default;
    };

    class ImageError final {
        public:
            static std::error_code invalidImageData() {
                return std::error_code(
                    static_cast<int>(ImageErrorCode::InvalidImageData),
                    ImageErrorCategory::instance()
                );
            }

            static std::error_code unsupportedChannels() {
                return std::error_code(
                    static_cast<int>(ImageErrorCode::UnsupportedChannels),
                    ImageErrorCategory::instance()
                );
            }

            static std::error_code decodeFailed() {
                return std::error_code(
                    static_cast<int>(ImageErrorCode::DecodeFailed),
                    ImageErrorCategory::instance()
                );
            }

        private:
            ImageError() = default;
    };
}

#endif


