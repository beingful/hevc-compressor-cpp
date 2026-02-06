#ifndef IMAGE_SAVER_H
#define IMAGE_SAVER_H

#include <expected>
#include <string>
#include "image_reader.hpp"
#include "../error/error.hpp"

namespace Image {
    class ImageSaver final {
        public:
            explicit ImageSaver(const ByteImage& image);

            std::expected<void, Error::Error> save(const std::string& outputPath) const;

        private:
            ByteImage _image;
    };
}

#endif
