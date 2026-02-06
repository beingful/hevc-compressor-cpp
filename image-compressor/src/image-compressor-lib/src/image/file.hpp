#ifndef FILE_H
#define FILE_H

#include <string>

namespace Image {
    class File final {
        public:
            explicit File(const std::string& filePath);

            std::string path;
            std::string name;
            std::string extension;

        private:
            static std::string extractBaseName(const std::string& filePath);
            static std::string toLower(std::string value);
    };
}

#endif
