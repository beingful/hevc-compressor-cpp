#ifndef I420_IMAGE_ERROR_H
#define I420_IMAGE_ERROR_H

#include <system_error>

namespace Error {
    enum class I420ImageErrorCode : int32_t {
        InvalidDimensions = 1,
        NonEvenDimensions = 2,
        UnexpectedStride = 3,
        PlaneSizeMismatch = 4
    };

    class I420ImageErrorCategory final : public std::error_category {
        public:
            static const I420ImageErrorCategory& instance() noexcept {
                static I420ImageErrorCategory category;
                return category;
            }

            const char* name() const noexcept {
                return "i420_image_error";
            }

            std::string message(int condition) const {
                I420ImageErrorCode code = static_cast<I420ImageErrorCode>(condition);
                switch (code) {
                    case I420ImageErrorCode::InvalidDimensions:
                        return "invalid image dimensions";
                    case I420ImageErrorCode::NonEvenDimensions:
                        return "image dimensions must be even for I420";
                    case I420ImageErrorCode::UnexpectedStride:
                        return "unexpected stride values for I420";
                    case I420ImageErrorCode::PlaneSizeMismatch:
                        return "I420 plane size mismatch";
                    default:
                        return "unknown i420 image error";
                }
            }

        private:
            I420ImageErrorCategory() = default;
    };

    class I420ImageError final {
        public:
            static std::error_code invalidDimensions() {
                return std::error_code(
                    static_cast<int>(I420ImageErrorCode::InvalidDimensions),
                    I420ImageErrorCategory::instance()
                );
            }

            static std::error_code nonEvenDimensions() {
                return std::error_code(
                    static_cast<int>(I420ImageErrorCode::NonEvenDimensions),
                    I420ImageErrorCategory::instance()
                );
            }

            static std::error_code unexpectedStride() {
                return std::error_code(
                    static_cast<int>(I420ImageErrorCode::UnexpectedStride),
                    I420ImageErrorCategory::instance()
                );
            }

            static std::error_code planeSizeMismatch() {
                return std::error_code(
                    static_cast<int>(I420ImageErrorCode::PlaneSizeMismatch),
                    I420ImageErrorCategory::instance()
                );
            }

        private:
            I420ImageError() = default;
    };
}

#endif


