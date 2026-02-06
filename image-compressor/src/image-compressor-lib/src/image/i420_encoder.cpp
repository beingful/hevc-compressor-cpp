#include <thread>
#include <algorithm>
#include "i420_encoder.hpp"
#include "../error/image_error.hpp"

namespace Image {

    I420Encoder::I420Encoder(const RgbImage& image) {
        _image = image;
        _workerCount = std::max(1u, static_cast<uint32_t>(std::thread::hardware_concurrency()));
    }

    std::expected<I420Image, Error::Error> I420Encoder::encode() const {
        std::expected<void, Error::Error> validation = validateImage();
        if (!validation.has_value()) {
            return std::unexpected(validation.error());
        }

        I420Image result;
        result.width = _image.width;
        result.height = _image.height;
        result.channelsPerPixel = _image.channelsPerPixel;
        result.yStride = _image.width;
        result.uStride = _image.width / 2;
        result.vStride = _image.width / 2;

        const int32_t ySize = _image.width * _image.height;
        const int32_t chromaSize = (_image.width / 2) * (_image.height / 2);

        result.yPlane.resize(static_cast<size_t>(ySize));
        result.uPlane.resize(static_cast<size_t>(chromaSize));
        result.vPlane.resize(static_cast<size_t>(chromaSize));

        convertLumaPlaneParallel(result.yPlane);
        convertChromaPlanesParallel(result.uPlane, result.vPlane);

        return result;
    }

    std::expected<void, Error::Error> I420Encoder::validateImage() const {
        if (_image.pixels == nullptr || _image.width <= 0 || _image.height <= 0) {
            return std::unexpected(Error::Error(Error::ImageError::invalidImageData(), __func__));
        }

        if (_image.channelsPerPixel < 3) {
            return std::unexpected(Error::Error(Error::ImageError::unsupportedChannels(), __func__));
        }

        return {};
    }

    void I420Encoder::convertLumaPlaneParallel(std::vector<uint8_t>& yPlane) const {
        const int32_t width = _image.width;
        const int32_t height = _image.height;
        const int32_t channelsPerPixel = _image.channelsPerPixel;
        const uint32_t workerCount = _workerCount;

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        const int32_t rowsPerThread =
            (height + static_cast<int32_t>(workerCount) - 1) /
            static_cast<int32_t>(workerCount);

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const int32_t startRow = static_cast<int32_t>(threadIndex) * rowsPerThread;
            const int32_t endRowExclusive = std::min(height, startRow + rowsPerThread);

            threads.emplace_back([=, &yPlane, this]() {
                for (int32_t pixelY = startRow; pixelY < endRowExclusive; pixelY++) {
                    const int32_t rowBaseIndex = pixelY * width;
                    for (int32_t pixelX = 0; pixelX < width; pixelX++) {
                        const int32_t pixelIndex = (rowBaseIndex + pixelX) * channelsPerPixel;
                        yPlane[static_cast<size_t>(rowBaseIndex + pixelX)] = processLumaPixel(pixelIndex);
                    }
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    void I420Encoder::convertChromaPlanesParallel(
        std::vector<uint8_t>& uPlane,
        std::vector<uint8_t>& vPlane
    ) const {
        const uint8_t* pixels = _image.pixels;
        const int32_t width = _image.width;
        const int32_t height = _image.height;
        const int32_t channelsPerPixel = _image.channelsPerPixel;
        const uint32_t workerCount = _workerCount;

        const int32_t chromaWidth = width / 2;
        const int32_t chromaHeight = height / 2;

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        const int32_t rowsPerThread =
            (chromaHeight + static_cast<int32_t>(workerCount) - 1) /
            static_cast<int32_t>(workerCount);

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const int32_t startRow = static_cast<int32_t>(threadIndex) * rowsPerThread;
            const int32_t endRowExclusive = std::min(chromaHeight, startRow + rowsPerThread);

            threads.emplace_back([=, &uPlane, &vPlane, this]() {
                for (int32_t chromaY = startRow; chromaY < endRowExclusive; chromaY++) {
                    for (int32_t chromaX = 0; chromaX < chromaWidth; chromaX++) {
                        ChromaPixel chromaPixel = processChromaPixel(chromaX, chromaY);

                        const int32_t chromaIndex = chromaY * chromaWidth + chromaX;

                        uPlane[static_cast<size_t>(chromaIndex)] = clampToByte(chromaPixel.u);
                        vPlane[static_cast<size_t>(chromaIndex)] = clampToByte(chromaPixel.v);
                    }
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    uint8_t I420Encoder::processLumaPixel(int32_t pixelIndex) const {
        const uint8_t* pixels = _image.pixels;

        const int32_t red = static_cast<int32_t>(pixels[pixelIndex + 0]);
        const int32_t green = static_cast<int32_t>(pixels[pixelIndex + 1]);
        const int32_t blue = static_cast<int32_t>(pixels[pixelIndex + 2]);

        const int32_t lumaNumerator =
            (_lumaRedCoefficient * red) +
            (_lumaGreenCoefficient * green) +
            (_lumaBlueCoefficient * blue);

        const int32_t luma = lumaNumerator >> _lumaShift;

        return clampToByte(luma);
    }

    I420Encoder::ChromaPixel I420Encoder::processChromaPixel(int32_t chromaX, int32_t chromaY) const {
        const uint8_t* pixels = _image.pixels;
        const int32_t width = _image.width;
        const int32_t channelsPerPixel = _image.channelsPerPixel;
    
        const int32_t x0 = chromaX * 2;
        const int32_t y0 = chromaY * 2;
    
        const int32_t p00 = (y0 * width + x0) * channelsPerPixel;
        const int32_t p10 = (y0 * width + (x0 + 1)) * channelsPerPixel;
        const int32_t p01 = ((y0 + 1) * width + x0) * channelsPerPixel;
        const int32_t p11 = ((y0 + 1) * width + (x0 + 1)) * channelsPerPixel;
    
        const int32_t redAverage = (pixels[p00] + pixels[p10] + pixels[p01] + pixels[p11]) / 4;
        const int32_t greenAverage = (pixels[p00 + 1] + pixels[p10 + 1] + pixels[p01 + 1] + pixels[p11 + 1]) / 4;
        const int32_t blueAverage = (pixels[p00 + 2] + pixels[p10 + 2] + pixels[p01 + 2] + pixels[p11 + 2]) / 4;
    
        const int32_t uNumerator =
            (_chromaURedCoefficient * redAverage) +
            (_chromaUGreenCoefficient * greenAverage) +
            (_chromaUBlueCoefficient * blueAverage);
    
        const int32_t vNumerator =
            (_chromaVRedCoefficient * redAverage) +
            (_chromaVGreenCoefficient * greenAverage) +
            (_chromaVBlueCoefficient * blueAverage);
    
        const int32_t uValue = (uNumerator >> _chromaShift) + _chromaBias;
        const int32_t vValue = (vNumerator >> _chromaShift) + _chromaBias;
    
        ChromaPixel chromaPixel;
        chromaPixel.u = clampToByte(uValue);
        chromaPixel.v = clampToByte(vValue);
    
        return chromaPixel;
    }

    uint8_t I420Encoder::clampToByte(int32_t value) const {
        const int32_t clampedLow = value < _byteMin ? _byteMin : value;
        const int32_t clampedHigh = clampedLow > _byteMax ? _byteMax : clampedLow;
        return static_cast<uint8_t>(clampedHigh);
    }
}
