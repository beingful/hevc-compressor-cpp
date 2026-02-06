#ifndef IMAGE_READER_H
#define IMAGE_READER_H

#include <array>
#include <cctype>
#include <expected>
#include <string>
#include <string_view>
#include <vector>
#include <algorithm>
#include "file.hpp"
#include "../error/error.hpp"

namespace Image {
    struct ImageExtension {
        public:
            static bool hasExtension(std::string_view extension) noexcept {
                std::string extensionLower(extension);

                std::transform(extensionLower.begin(), extensionLower.end(), extensionLower.begin(),
                    [](unsigned char symbol) {
                        return static_cast<char>(std::tolower(symbol));
                    });

                return std::any_of(_values.begin(), _values.end(),
                    [&](std::string_view imageExtension) {
                        return imageExtension == extensionLower;
                    });
            }

        private:
            static inline const std::array<std::string_view, 8> _values = {
                std::string_view{".png"},
                std::string_view{".jpg"},
                std::string_view{".jpeg"},
                std::string_view{".bmp"},
                std::string_view{".gif"},
                std::string_view{".tiff"},
                std::string_view{".webp"},
                std::string_view{".ppm"}
            };
    };

    struct ByteImage final {
        std::vector<uint8_t> bytes;
        std::string extension;
    };

    class ImageReader final {
        public:
            ImageReader() = default;

            std::expected<ByteImage, Error::Error> read(const File& file) const;

        private:
            std::expected<void, Error::Error> validatePath(const File& file) const;
            std::expected<std::vector<uint8_t>, Error::Error> readFileBytes(const std::string& path) const;
    };
}

#endif
