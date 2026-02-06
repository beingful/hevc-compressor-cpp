#include <cerrno>
#include <cstdio>
#include "image_saver.hpp"
#include "../error/file_error.hpp"

namespace Image {
    ImageSaver::ImageSaver(const ByteImage& image)
        : _image(image) {
    }

    std::expected<void, Error::Error> ImageSaver::save(const std::string& outputPath) const {
        if (outputPath.empty()) {
            return std::unexpected(Error::Error(Error::FileError::fileNameNotDefined(), __func__));
        }

        if (_image.bytes.empty()) {
            return std::unexpected(Error::Error(Error::FileError::fileEmpty(), __func__));
        }

        std::FILE* fileHandle = std::fopen(outputPath.c_str(), "wb");
        if (fileHandle == nullptr) {
            return std::unexpected(Error::Error::fromErrno(errno, __func__));
        }

        const size_t written = std::fwrite(_image.bytes.data(), 1, _image.bytes.size(), fileHandle);
        std::fclose(fileHandle);

        if (written != _image.bytes.size()) {
            return std::unexpected(Error::Error(Error::FileError::fileNotRead(), __func__));
        }

        return {};
    }
}
