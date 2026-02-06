#include <cctype>
#include <cerrno>
#include <cstdio>
#include <string>
#include "image_reader.hpp"
#include "../error/file_error.hpp"

namespace Image {
    std::expected<ByteImage, Error::Error> ImageReader::read(const File& file) const {
        std::expected<void, Error::Error> pathValidationResult = validatePath(file);
        if (!pathValidationResult.has_value()) {
            return std::unexpected(pathValidationResult.error());
        }

        std::expected<std::vector<uint8_t>, Error::Error> readBytesResult = readFileBytes(file.path);
        if (!readBytesResult.has_value()) {
            return std::unexpected(readBytesResult.error());
        }

        ByteImage byteImage;
        byteImage.bytes = std::move(readBytesResult.value());
        byteImage.extension = file.extension;

        return byteImage;
    }

    std::expected<void, Error::Error> ImageReader::validatePath(const File& file) const {
        if (file.path.empty()) {
            return std::unexpected(Error::Error(Error::FileError::fileNameNotDefined(), __func__));
        }

        if (file.extension.empty()) {
            return std::unexpected(Error::Error(Error::FileError::fileNameNotImage(), __func__));
        }

        if (!ImageExtension::hasExtension(file.extension)) {
            return std::unexpected(Error::Error(Error::FileError::fileNameNotImage(), __func__));
        }

        return {};
    }

    std::expected<std::vector<uint8_t>, Error::Error> ImageReader::readFileBytes(const std::string& path) const {
        std::FILE* fileStream = std::fopen(path.c_str(), "rb");
        if (fileStream == nullptr) {
            return std::unexpected(Error::Error::fromErrno(errno, __func__));
        }

        std::fseek(fileStream, 0, SEEK_END);
        long fileSize = std::ftell(fileStream);
        std::fseek(fileStream, 0, SEEK_SET);

        if (fileSize <= 0) {
            std::fclose(fileStream);
            return std::unexpected(Error::Error(Error::FileError::fileEmpty(), __func__));
        }

        std::vector<uint8_t> bytes(static_cast<size_t>(fileSize));
        const size_t readSymbols = std::fread(bytes.data(), 1, bytes.size(), fileStream);
        std::fclose(fileStream);

        if (readSymbols != bytes.size()) {
            return std::unexpected(Error::Error(Error::FileError::fileNotRead(), __func__));
        }

        return bytes;
    }
}
