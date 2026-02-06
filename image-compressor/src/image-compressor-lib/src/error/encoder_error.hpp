#ifndef ENCODER_ERROR_H
#define ENCODER_ERROR_H

#include <system_error>

namespace Error {
    enum class EncoderErrorCode : int32_t {
        ParamAllocFailed = 1,
        EncoderOpenFailed = 2,
        PictureAllocFailed = 3,
        EncodeFailed = 4,
        FlushFailed = 5,
        WriteFailed = 6
    };

    class EncoderErrorCategory final : public std::error_category {
        public:
            static const EncoderErrorCategory& instance() noexcept {
                static EncoderErrorCategory category;
                return category;
            }

            const char* name() const noexcept {
                return "encoder_error";
            }

            std::string message(int condition) const {
                EncoderErrorCode code = static_cast<EncoderErrorCode>(condition);
                switch (code) {
                    case EncoderErrorCode::ParamAllocFailed:
                        return "failed to allocate encoder parameters";
                    case EncoderErrorCode::EncoderOpenFailed:
                        return "failed to open encoder";
                    case EncoderErrorCode::PictureAllocFailed:
                        return "failed to allocate picture";
                    case EncoderErrorCode::EncodeFailed:
                        return "encoding failed";
                    case EncoderErrorCode::FlushFailed:
                        return "encoder flush failed";
                    case EncoderErrorCode::WriteFailed:
                        return "failed to write output file";
                    default:
                        return "unknown encoder error";
                }
            }

        private:
            EncoderErrorCategory() = default;
    };

    class EncoderError final {
        public:
            static std::error_code paramAllocFailed() {
                return std::error_code(
                    static_cast<int>(EncoderErrorCode::ParamAllocFailed),
                    EncoderErrorCategory::instance()
                );
            }

            static std::error_code encoderOpenFailed() {
                return std::error_code(
                    static_cast<int>(EncoderErrorCode::EncoderOpenFailed),
                    EncoderErrorCategory::instance()
                );
            }

            static std::error_code pictureAllocFailed() {
                return std::error_code(
                    static_cast<int>(EncoderErrorCode::PictureAllocFailed),
                    EncoderErrorCategory::instance()
                );
            }

            static std::error_code encodeFailed() {
                return std::error_code(
                    static_cast<int>(EncoderErrorCode::EncodeFailed),
                    EncoderErrorCategory::instance()
                );
            }

            static std::error_code flushFailed() {
                return std::error_code(
                    static_cast<int>(EncoderErrorCode::FlushFailed),
                    EncoderErrorCategory::instance()
                );
            }

            static std::error_code writeFailed() {
                return std::error_code(
                    static_cast<int>(EncoderErrorCode::WriteFailed),
                    EncoderErrorCategory::instance()
                );
            }

        private:
            EncoderError() = default;
    };
}

#endif


