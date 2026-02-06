#include <thread>
#include <algorithm>
#include "i420_decoder.hpp"
#include "../error/i420_image_error.hpp"

namespace Image {
    I420Decoder::I420Decoder(const I420Image& image)
        : _image(image) {
        _workerCount = std::max(1u, static_cast<uint32_t>(std::thread::hardware_concurrency()));
    }

    std::expected<RgbImage, Error::Error> I420Decoder::decode() const {
        std::expected<void, Error::Error> validation = validateImage();
        if (!validation.has_value()) {
            return std::unexpected(validation.error());
        }

        const int32_t rgbPixelCount = _image.width * _image.height * _image.channelsPerPixel;
        uint8_t* rgbPixels = new uint8_t[static_cast<size_t>(rgbPixelCount)];

        decodeParallel(rgbPixels);

        RgbImage decodedImage;
        decodedImage.pixels = rgbPixels;
        decodedImage.width = _image.width;
        decodedImage.height = _image.height;
        decodedImage.channelsPerPixel = _image.channelsPerPixel;

        return decodedImage;
    }

    std::expected<void, Error::Error> I420Decoder::validateImage() const {
        if (_image.width <= 0 || _image.height <= 0) {
            return std::unexpected(Error::Error(Error::I420ImageError::invalidDimensions(), __func__));
        }

        if (_image.channelsPerPixel < 3) {
            return std::unexpected(Error::Error(Error::I420ImageError::invalidDimensions(), __func__));
        }

        if ((_image.width % 2) != 0 || (_image.height % 2) != 0) {
            return std::unexpected(Error::Error(Error::I420ImageError::nonEvenDimensions(), __func__));
        }

        if (_image.yStride != _image.width || _image.uStride != _image.width / 2 || _image.vStride != _image.width / 2) {
            return std::unexpected(Error::Error(Error::I420ImageError::unexpectedStride(), __func__));
        }

        const int32_t expectedYSize = _image.width * _image.height;
        const int32_t expectedCSize = (_image.width / 2) * (_image.height / 2);

        if (static_cast<int32_t>(_image.yPlane.size()) != expectedYSize ||
            static_cast<int32_t>(_image.uPlane.size()) != expectedCSize ||
            static_cast<int32_t>(_image.vPlane.size()) != expectedCSize) {
            return std::unexpected(Error::Error(Error::I420ImageError::planeSizeMismatch(), __func__));
        }

        return {};
    }

    uint8_t I420Decoder::clampToByte(int32_t value) {
        const int32_t clampedLow = value < _byteMin ? _byteMin : value;
        const int32_t clampedHigh = clampedLow > _byteMax ? _byteMax : clampedLow;
        return static_cast<uint8_t>(clampedHigh);
    }

    void I420Decoder::decodeLumaPlaneParallel(uint8_t* rgbPixels) const {
        const uint32_t workerCount = _workerCount;
        const int32_t rowsPerThread =
            (_image.height + static_cast<int32_t>(workerCount) - 1) /
            static_cast<int32_t>(workerCount);

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const int32_t startRow = static_cast<int32_t>(threadIndex) * rowsPerThread;
            const int32_t endRowExclusive = std::min(_image.height, startRow + rowsPerThread);

            threads.emplace_back([=, this]() {
                for (int32_t pixelY = startRow; pixelY < endRowExclusive; pixelY++) {
                    for (int32_t pixelX = 0; pixelX < _image.width; pixelX++) {
                        const int32_t rgbIndex = (pixelY * _image.width + pixelX) * _image.channelsPerPixel;
                        const uint8_t lumaPixel = processLumaPixel(pixelX, pixelY);
                        rgbPixels[rgbIndex + 0] = lumaPixel;
                        rgbPixels[rgbIndex + 1] = lumaPixel;
                        rgbPixels[rgbIndex + 2] = lumaPixel;
                        if (_image.channelsPerPixel == 4) {
                            rgbPixels[rgbIndex + 3] = 255;
                        }
                    }
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    void I420Decoder::decodeChromaPlanesParallel(uint8_t* rgbPixels) const {
        const uint32_t workerCount = _workerCount;
        const int32_t chromaHeight = _image.height / 2;
        const int32_t rowsPerThread =
            (chromaHeight + static_cast<int32_t>(workerCount) - 1) /
            static_cast<int32_t>(workerCount);

        std::vector<std::thread> threads;
        threads.reserve(static_cast<size_t>(workerCount));

        for (uint32_t threadIndex = 0; threadIndex < workerCount; threadIndex++) {
            const int32_t startRow = static_cast<int32_t>(threadIndex) * rowsPerThread;
            const int32_t endRowExclusive = std::min(chromaHeight, startRow + rowsPerThread);

            threads.emplace_back([=, this]() {
                for (int32_t chromaY = startRow; chromaY < endRowExclusive; chromaY++) {
                    for (int32_t chromaX = 0; chromaX < _image.width / 2; chromaX++) {
                        const ChromaPixel chromaPixel = processChromaPixel(chromaX, chromaY);

                        const int32_t pixelX = chromaX * 2;
                        const int32_t pixelY = chromaY * 2;

                        const int32_t topLeftIndex = (pixelY * _image.width + pixelX) * _image.channelsPerPixel;
                        const int32_t topRightIndex = (pixelY * _image.width + (pixelX + 1)) * _image.channelsPerPixel;
                        const int32_t bottomLeftIndex = ((pixelY + 1) * _image.width + pixelX) * _image.channelsPerPixel;
                        const int32_t bottomRightIndex = ((pixelY + 1) * _image.width + (pixelX + 1)) * _image.channelsPerPixel;

                        rgbPixels[topLeftIndex + 0] = clampToByte(static_cast<int32_t>(rgbPixels[topLeftIndex + 0]) + chromaPixel.redComponent);
                        rgbPixels[topLeftIndex + 1] = clampToByte(static_cast<int32_t>(rgbPixels[topLeftIndex + 1]) + chromaPixel.greenComponent);
                        rgbPixels[topLeftIndex + 2] = clampToByte(static_cast<int32_t>(rgbPixels[topLeftIndex + 2]) + chromaPixel.blueComponent);

                        rgbPixels[topRightIndex + 0] = clampToByte(static_cast<int32_t>(rgbPixels[topRightIndex + 0]) + chromaPixel.redComponent);
                        rgbPixels[topRightIndex + 1] = clampToByte(static_cast<int32_t>(rgbPixels[topRightIndex + 1]) + chromaPixel.greenComponent);
                        rgbPixels[topRightIndex + 2] = clampToByte(static_cast<int32_t>(rgbPixels[topRightIndex + 2]) + chromaPixel.blueComponent);

                        rgbPixels[bottomLeftIndex + 0] = clampToByte(static_cast<int32_t>(rgbPixels[bottomLeftIndex + 0]) + chromaPixel.redComponent);
                        rgbPixels[bottomLeftIndex + 1] = clampToByte(static_cast<int32_t>(rgbPixels[bottomLeftIndex + 1]) + chromaPixel.greenComponent);
                        rgbPixels[bottomLeftIndex + 2] = clampToByte(static_cast<int32_t>(rgbPixels[bottomLeftIndex + 2]) + chromaPixel.blueComponent);

                        rgbPixels[bottomRightIndex + 0] = clampToByte(static_cast<int32_t>(rgbPixels[bottomRightIndex + 0]) + chromaPixel.redComponent);
                        rgbPixels[bottomRightIndex + 1] = clampToByte(static_cast<int32_t>(rgbPixels[bottomRightIndex + 1]) + chromaPixel.greenComponent);
                        rgbPixels[bottomRightIndex + 2] = clampToByte(static_cast<int32_t>(rgbPixels[bottomRightIndex + 2]) + chromaPixel.blueComponent);
                    }
                }
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    uint8_t I420Decoder::processLumaPixel(int32_t pixelX, int32_t pixelY) const {
        const int32_t yIndex = pixelY * _image.yStride + pixelX;
        return _image.yPlane[static_cast<size_t>(yIndex)];
    }

    I420Decoder::ChromaPixel I420Decoder::processChromaPixel(int32_t chromaX, int32_t chromaY) const {
        const int32_t chromaIndex = chromaY * _image.uStride + chromaX;

        const int32_t uValue = static_cast<int32_t>(_image.uPlane[static_cast<size_t>(chromaIndex)]) - _chromaBias;
        const int32_t vValue = static_cast<int32_t>(_image.vPlane[static_cast<size_t>(chromaIndex)]) - _chromaBias;

        ChromaPixel chromaPixel;
        chromaPixel.redComponent = (_redChromaVCoefficient * vValue) >> _chromaShift;
        chromaPixel.greenComponent = -((_greenChromaUCoefficient * uValue + _greenChromaVCoefficient * vValue) >> _chromaShift);
        chromaPixel.blueComponent = (_blueChromaUCoefficient * uValue) >> _chromaShift;

        return chromaPixel;
    }

    void I420Decoder::decodeParallel(uint8_t* rgbPixels) const {
        decodeLumaPlaneParallel(rgbPixels);
        decodeChromaPlanesParallel(rgbPixels);
    }
}
