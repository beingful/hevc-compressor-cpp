#include <algorithm>
#include <cstring>
#include <memory>
#include <thread>
#include <libde265/de265.h>
#include "hevc_decoder.hpp"
#include "../error/decoder_error.hpp"
#include "../error/image_error.hpp"

namespace Image {

    HevcDecoder::HevcDecoder(const DecoderSettings& settings)
        : _settings(settings) {
        if (_settings.workerCount <= 0) {
            _settings.workerCount = std::max(1u, static_cast<uint32_t>(std::thread::hardware_concurrency()));
        }
    }

    std::expected<std::reference_wrapper<I420Image>, Error::Error> HevcDecoder::decode(const std::vector<uint8_t>& hevcBytes) {
        std::expected<void, Error::Error> validation = validateBitstream(hevcBytes);
        if (!validation.has_value()) {
            return std::unexpected(validation.error());
        }

        de265_decoder_context* decoder = de265_new_decoder();
        if (decoder == nullptr) {
            return std::unexpected(Error::Error(Error::DecoderError::decoderAllocFailed(), __func__));
        }

        std::unique_ptr<de265_decoder_context, void(*)(de265_decoder_context*)> decoderGuard(
            decoder,
            [](de265_decoder_context* decoderContext) {
                de265_free_decoder(decoderContext);
            }
        );

        const de265_error startThreadsResult = de265_start_worker_threads(decoder, _settings.workerCount);
        if (!de265_isOK(startThreadsResult)) {
            return std::unexpected(Error::Error(Error::DecoderError::workerThreadsStartFailed(), __func__));
        }

        const de265_error pushResult = de265_push_data(
            decoder,
            hevcBytes.data(),
            static_cast<int32_t>(hevcBytes.size()),
            0,
            nullptr
        );

        if (!de265_isOK(pushResult)) {
            return std::unexpected(Error::Error(Error::DecoderError::pushDataFailed(), __func__));
        }

        const de265_error flushResult = de265_flush_data(decoder);
        if (!de265_isOK(flushResult)) {
            return std::unexpected(Error::Error(Error::DecoderError::flushFailed(), __func__));
        }

        int32_t more = 1;

        while (more != 0) {
            const de265_error decodeResult = de265_decode(decoder, &more);
            if (decodeResult != DE265_OK && decodeResult != DE265_ERROR_WAITING_FOR_INPUT_DATA) {
                return std::unexpected(Error::Error(Error::DecoderError::decodeFailed(), __func__));
            }

            const de265_image* decodedPicture = de265_get_next_picture(decoder);
            if (decodedPicture != nullptr) {
                std::expected<void, Error::Error> copyResult = copyDecodedPictureToI420(decodedPicture);
                if (!copyResult.has_value()) {
                    return std::unexpected(copyResult.error());
                }

                de265_release_next_picture(decoder);
                return std::ref(_decodedImage);
            }
        }

        return std::unexpected(Error::Error(Error::DecoderError::noPictureDecoded(), __func__));
    }

    std::expected<void, Error::Error> HevcDecoder::validateBitstream(const std::vector<uint8_t>& hevcBytes) const {
        if (hevcBytes.empty()) {
            return std::unexpected(Error::Error(Error::ImageError::invalidImageData(), __func__));
        }

        return {};
    }

    std::expected<void, Error::Error> HevcDecoder::copyDecodedPictureToI420(const de265_image* decodedPicture) {
        const de265_chroma chroma = de265_get_chroma_format(decodedPicture);
        if (chroma != de265_chroma_420) {
            return std::unexpected(Error::Error(Error::DecoderError::unsupportedChromaFormat(), __func__));
        }

        if (de265_get_bits_per_pixel(decodedPicture, 0) > 8 ||
            de265_get_bits_per_pixel(decodedPicture, 1) > 8 ||
            de265_get_bits_per_pixel(decodedPicture, 2) > 8) {
            return std::unexpected(Error::Error(Error::DecoderError::unsupportedBitDepth(), __func__));
        }

        int32_t sourceYStride = 0;
        int32_t sourceUStride = 0;
        int32_t sourceVStride = 0;

        const uint8_t* yPlane = de265_get_image_plane(decodedPicture, 0, &sourceYStride);
        const uint8_t* uPlane = de265_get_image_plane(decodedPicture, 1, &sourceUStride);
        const uint8_t* vPlane = de265_get_image_plane(decodedPicture, 2, &sourceVStride);

        if (yPlane == nullptr) {
            return std::unexpected(Error::Error(Error::DecoderError::decodeFailed(), __func__));
        }

        _decodedImage.width = de265_get_image_width(decodedPicture, 0);
        _decodedImage.height = de265_get_image_height(decodedPicture, 0);
        _decodedImage.channelsPerPixel = 3;
        _decodedImage.yStride = _decodedImage.width;
        _decodedImage.uStride = _decodedImage.width / 2;
        _decodedImage.vStride = _decodedImage.width / 2;

        const int32_t yPlaneSize = _decodedImage.width * _decodedImage.height;
        const int32_t chromaPlaneSize = (_decodedImage.width / 2) * (_decodedImage.height / 2);

        _decodedImage.yPlane.resize(static_cast<size_t>(yPlaneSize));
        _decodedImage.uPlane.resize(static_cast<size_t>(chromaPlaneSize));
        _decodedImage.vPlane.resize(static_cast<size_t>(chromaPlaneSize));

        if (uPlane == nullptr || vPlane == nullptr) {
            return std::unexpected(Error::Error(Error::DecoderError::decodeFailed(), __func__));
        }

        copyLumaPlaneParallel(yPlane, sourceYStride, _decodedImage);
        copyChromaPlanesParallel(uPlane, sourceUStride, vPlane, sourceVStride, _decodedImage);

        return {};
    }

    void HevcDecoder::copyLumaPlaneParallel(
        const uint8_t* sourcePlane,
        int32_t sourceStride,
        I420Image& target
    ) const {
        const uint32_t workerCount = static_cast<uint32_t>(_settings.workerCount);
        const int32_t rowsPerThread =
            (target.height + static_cast<int32_t>(workerCount) - 1) /
            static_cast<int32_t>(workerCount);

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const int32_t startRow = static_cast<int32_t>(threadIndex) * rowsPerThread;
            const int32_t endRowExclusive = std::min(target.height, startRow + rowsPerThread);

            threads.emplace_back([=, &target]() {
                for (int32_t row = startRow; row < endRowExclusive; row++) {
                    std::memcpy(
                        target.yPlane.data() + static_cast<size_t>(row * target.yStride),
                        sourcePlane + static_cast<size_t>(row * sourceStride),
                        static_cast<size_t>(target.width)
                    );
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    void HevcDecoder::copyChromaPlanesParallel(
        const uint8_t* sourceUPlane,
        int32_t sourceUStride,
        const uint8_t* sourceVPlane,
        int32_t sourceVStride,
        I420Image& target
    ) const {
        const int32_t chromaHeight = target.height / 2;
        const int32_t chromaWidth = target.width / 2;
        const uint32_t workerCount = static_cast<uint32_t>(_settings.workerCount);
        const int32_t rowsPerThread =
            (chromaHeight + static_cast<int32_t>(workerCount) - 1) /
            static_cast<int32_t>(workerCount);

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const int32_t startRow = static_cast<int32_t>(threadIndex) * rowsPerThread;
            const int32_t endRowExclusive = std::min(chromaHeight, startRow + rowsPerThread);

            threads.emplace_back([=, &target]() {
                for (int32_t row = startRow; row < endRowExclusive; row++) {
                    std::memcpy(
                        target.uPlane.data() + static_cast<size_t>(row * target.uStride),
                        sourceUPlane + static_cast<size_t>(row * sourceUStride),
                        static_cast<size_t>(chromaWidth)
                    );

                    std::memcpy(
                        target.vPlane.data() + static_cast<size_t>(row * target.vStride),
                        sourceVPlane + static_cast<size_t>(row * sourceVStride),
                        static_cast<size_t>(chromaWidth)
                    );
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }
}
