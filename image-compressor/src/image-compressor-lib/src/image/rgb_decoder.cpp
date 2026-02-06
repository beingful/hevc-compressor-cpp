#include <cstring>
#include <sstream>
#include <thread>
#include <algorithm>
#include "rgb_decoder.hpp"
#include "../error/image_error.hpp"

namespace Image {
    RgbDecoder::RgbDecoder(const RgbImage& image, const std::string& extension)
        : _image(image), _extension(extension) {
        _workerCount = std::max(1u, static_cast<uint32_t>(std::thread::hardware_concurrency()));
    }

    std::expected<ByteImage, Error::Error> RgbDecoder::decode() const {
        std::expected<void, Error::Error> validation = validateImage();
        if (!validation.has_value()) {
            return std::unexpected(validation.error());
        }

        const std::string header = buildHeader();

        const size_t pixelCount = static_cast<size_t>(_image.width) * static_cast<size_t>(_image.height);

        ByteImage byteImage;
        byteImage.extension = ".jpg";
        byteImage.bytes.resize(header.size() + pixelCount * 3);

        std::memcpy(byteImage.bytes.data(), header.data(), header.size());

        encodePixelsParallel(byteImage, header.size());

        return byteImage;
    }

    std::expected<void, Error::Error> RgbDecoder::validateImage() const {
        if (_image.pixels == nullptr || _image.width <= 0 || _image.height <= 0) {
            return std::unexpected(Error::Error(Error::ImageError::invalidImageData(), __func__));
        }

        if (_image.channelsPerPixel < 3) {
            return std::unexpected(Error::Error(Error::ImageError::unsupportedChannels(), __func__));
        }

        return {};
    }

    std::string RgbDecoder::buildHeader() const {
        std::ostringstream headerBuilder;
        headerBuilder << "P6\n" << _image.width << " " << _image.height << "\n255\n";
        return headerBuilder.str();
    }

    void RgbDecoder::encodePixelsParallel(ByteImage& byteImage, size_t headerSize) const {
        const size_t pixelCount = static_cast<size_t>(_image.width) * static_cast<size_t>(_image.height);
        const uint32_t workerCount = _workerCount;
        const size_t pixelsPerThread =
            (pixelCount + static_cast<size_t>(workerCount) - 1) /
            static_cast<size_t>(workerCount);

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const size_t startPixel = static_cast<size_t>(threadIndex) * pixelsPerThread;
            const size_t endPixelExclusive = std::min(pixelCount, startPixel + pixelsPerThread);

            threads.emplace_back([=, &byteImage, this]() {
                for (size_t pixelIndex = startPixel; pixelIndex < endPixelExclusive; pixelIndex++) {
                    processPixel(pixelIndex, byteImage, headerSize);
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    void RgbDecoder::processPixel(size_t pixelIndex, ByteImage& byteImage, size_t headerSize) const {
        const size_t srcIndex = pixelIndex * static_cast<size_t>(_image.channelsPerPixel);
        const size_t dstIndex = headerSize + pixelIndex * 3;

        byteImage.bytes[dstIndex + 0] = _image.pixels[srcIndex + 0];
        byteImage.bytes[dstIndex + 1] = _image.pixels[srcIndex + 1];
        byteImage.bytes[dstIndex + 2] = _image.pixels[srcIndex + 2];
    }
}
