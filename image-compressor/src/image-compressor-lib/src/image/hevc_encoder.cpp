#include <cstdio>
#include "hevc_encoder.hpp"
#include "../error/i420_image_error.hpp"
#include "../error/encoder_error.hpp"

namespace Image {

    HevcEncoder::HevcEncoder(const EncoderSettings& settings)
        : _settings(settings) {
    }

    std::expected<std::vector<uint8_t>, Error::Error> HevcEncoder::encodeToHevcBytes(const I420Image& image) const {
        std::expected<void, Error::Error> validation = validateImage(image);
        if (!validation.has_value()) {
            return std::unexpected(validation.error());
        }

        x265_param* params = x265_param_alloc();
        if (params == nullptr) {
            return std::unexpected(Error::Error(Error::EncoderError::paramAllocFailed(), __func__));
        }

        x265_param_default_preset(params, _settings.preset.c_str(), _settings.tune.c_str());

        params->sourceWidth = image.width;
        params->sourceHeight = image.height;
        params->internalCsp = X265_CSP_I420;

        params->fpsNum = 1;
        params->fpsDenom = 1;

        params->bAnnexB = _settings.annexB ? 1 : 0;
        params->bRepeatHeaders = _settings.repeatHeaders ? 1 : 0;

        params->rc.rateControlMode = X265_RC_CRF;
        params->rc.rfConstant = static_cast<double>(_settings.crf);

        x265_encoder* encoder = x265_encoder_open(params);
        if (encoder == nullptr) {
            x265_param_free(params);
            return std::unexpected(Error::Error(Error::EncoderError::encoderOpenFailed(), __func__));
        }

        x265_picture* inputPicture = x265_picture_alloc();
        if (inputPicture == nullptr) {
            x265_encoder_close(encoder);
            x265_param_free(params);
            return std::unexpected(Error::Error(Error::EncoderError::pictureAllocFailed(), __func__));
        }

        x265_picture_init(params, inputPicture);

        inputPicture->planes[0] = const_cast<uint8_t*>(image.yPlane.data());
        inputPicture->planes[1] = const_cast<uint8_t*>(image.uPlane.data());
        inputPicture->planes[2] = const_cast<uint8_t*>(image.vPlane.data());

        inputPicture->stride[0] = image.yStride;
        inputPicture->stride[1] = image.uStride;
        inputPicture->stride[2] = image.vStride;

        inputPicture->pts = 0;

        std::vector<uint8_t> outputBytes;

        x265_nal* nals = nullptr;
        uint32_t nalCount = 0;
        x265_picture outputPicture;

        const int32_t encodeResult = x265_encoder_encode(encoder, &nals, &nalCount, inputPicture, &outputPicture);
        if (encodeResult < 0) {
            x265_picture_free(inputPicture);
            x265_encoder_close(encoder);
            x265_param_free(params);
            return std::unexpected(Error::Error(Error::EncoderError::encodeFailed(), __func__));
        }

        appendNalsToVector(nals, nalCount, outputBytes);

        while (true) {
            x265_nal* flushNals = nullptr;
            uint32_t flushNalCount = 0;
            x265_picture flushOutputPicture;

            const int32_t flushResult = x265_encoder_encode(encoder, &flushNals, &flushNalCount, nullptr, &flushOutputPicture);
            if (flushResult < 0) {
                x265_picture_free(inputPicture);
                x265_encoder_close(encoder);
                x265_param_free(params);
                return std::unexpected(Error::Error(Error::EncoderError::flushFailed(), __func__));
            }

            if (flushNalCount == 0) {
                break;
            }

            appendNalsToVector(flushNals, flushNalCount, outputBytes);
        }

        x265_picture_free(inputPicture);
        x265_encoder_close(encoder);
        x265_param_free(params);

        return outputBytes;
    }

    std::expected<void, Error::Error> HevcEncoder::encodeToHevcFile(const I420Image& image, const std::string& outputPath) const {
        std::expected<std::vector<uint8_t>, Error::Error> bytesResult = encodeToHevcBytes(image);
        if (!bytesResult.has_value()) {
            return std::unexpected(bytesResult.error());
        }

        std::expected<void, Error::Error> writeResult = writeBytesToFile(bytesResult.value(), outputPath);
        if (!writeResult.has_value()) {
            return std::unexpected(writeResult.error());
        }

        return {};
    }

    void HevcEncoder::appendNalsToVector(const x265_nal* nals, uint32_t nalCount, std::vector<uint8_t>& output) {
        for (uint32_t nalIndex = 0; nalIndex < nalCount; nalIndex++) {
            const x265_nal& nalUnit = nals[nalIndex];
            const size_t oldSize = output.size();
            const size_t addSize = static_cast<size_t>(nalUnit.sizeBytes);
            output.resize(oldSize + addSize);
            std::memcpy(output.data() + oldSize, nalUnit.payload, addSize);
        }
    }

    std::expected<void, Error::Error> HevcEncoder::writeBytesToFile(const std::vector<uint8_t>& bytes, const std::string& outputPath) {
        std::FILE* fileHandle = std::fopen(outputPath.c_str(), "wb");
        if (fileHandle == nullptr) {
            return std::unexpected(Error::Error(Error::EncoderError::writeFailed(), __func__));
        }

        const size_t written = std::fwrite(bytes.data(), 1, bytes.size(), fileHandle);
        std::fclose(fileHandle);

        if (written != bytes.size()) {
            return std::unexpected(Error::Error(Error::EncoderError::writeFailed(), __func__));
        }

        return {};
    }

    std::expected<void, Error::Error> HevcEncoder::validateImage(const I420Image& image) const {
        if (image.width <= 0 || image.height <= 0) {
            return std::unexpected(Error::Error(Error::I420ImageError::invalidDimensions(), __func__));
        }
        if ((image.width % 2) != 0 || (image.height % 2) != 0) {
            return std::unexpected(Error::Error(Error::I420ImageError::nonEvenDimensions(), __func__));
        }
        if (image.yStride != image.width || image.uStride != image.width / 2 || image.vStride != image.width / 2) {
            return std::unexpected(Error::Error(Error::I420ImageError::unexpectedStride(), __func__));
        }

        const int32_t expectedYSize = image.width * image.height;
        const int32_t expectedCSize = (image.width / 2) * (image.height / 2);

        if (static_cast<int32_t>(image.yPlane.size()) != expectedYSize) {
            return std::unexpected(Error::Error(Error::I420ImageError::planeSizeMismatch(), __func__));
        }
        if (static_cast<int32_t>(image.uPlane.size()) != expectedCSize) {
            return std::unexpected(Error::Error(Error::I420ImageError::planeSizeMismatch(), __func__));
        }
        if (static_cast<int32_t>(image.vPlane.size()) != expectedCSize) {
            return std::unexpected(Error::Error(Error::I420ImageError::planeSizeMismatch(), __func__));
        }

        return {};
    }
}


