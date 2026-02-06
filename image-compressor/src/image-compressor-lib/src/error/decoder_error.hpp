#ifndef DECODER_ERROR_H
#define DECODER_ERROR_H

#include <system_error>

namespace Error {
    enum class DecoderErrorCode : int32_t {
        DecoderAllocFailed = 1,
        WorkerThreadsStartFailed = 2,
        PushDataFailed = 3,
        FlushFailed = 4,
        DecodeFailed = 5,
        UnsupportedChromaFormat = 6,
        UnsupportedBitDepth = 7,
        NoPictureDecoded = 8
    };

    class DecoderErrorCategory final : public std::error_category {
        public:
            static const DecoderErrorCategory& instance() noexcept {
                static DecoderErrorCategory category;
                return category;
            }

            const char* name() const noexcept {
                return "decoder_error";
            }

            std::string message(int condition) const {
                DecoderErrorCode code = static_cast<DecoderErrorCode>(condition);
                switch (code) {
                    case DecoderErrorCode::DecoderAllocFailed:
                        return "failed to allocate decoder";
                    case DecoderErrorCode::WorkerThreadsStartFailed:
                        return "failed to start decoder worker threads";
                    case DecoderErrorCode::PushDataFailed:
                        return "failed to push hevc bytestream to decoder";
                    case DecoderErrorCode::FlushFailed:
                        return "failed to flush decoder input";
                    case DecoderErrorCode::DecodeFailed:
                        return "decoding failed";
                    case DecoderErrorCode::UnsupportedChromaFormat:
                        return "unsupported chroma format";
                    case DecoderErrorCode::UnsupportedBitDepth:
                        return "unsupported bit depth";
                    case DecoderErrorCode::NoPictureDecoded:
                        return "no decoded picture produced";
                    default:
                        return "unknown decoder error";
                }
            }

        private:
            DecoderErrorCategory() = default;
    };

    class DecoderError final {
        public:
            static std::error_code decoderAllocFailed() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::DecoderAllocFailed),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code workerThreadsStartFailed() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::WorkerThreadsStartFailed),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code pushDataFailed() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::PushDataFailed),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code flushFailed() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::FlushFailed),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code decodeFailed() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::DecodeFailed),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code unsupportedChromaFormat() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::UnsupportedChromaFormat),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code unsupportedBitDepth() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::UnsupportedBitDepth),
                    DecoderErrorCategory::instance()
                );
            }

            static std::error_code noPictureDecoded() {
                return std::error_code(
                    static_cast<int>(DecoderErrorCode::NoPictureDecoded),
                    DecoderErrorCategory::instance()
                );
            }

        private:
            DecoderError() = default;
    };
}

#endif
