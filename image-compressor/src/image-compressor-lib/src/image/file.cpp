#include <algorithm>
#include <cctype>
#include "file.hpp"

namespace Image {
    File::File(const std::string& filePath)
        : path(filePath) {
        const std::string baseName = extractBaseName(path);

        if (baseName.empty()) {
            name = std::string();
            extension = std::string();
        }
        else {
            const size_t lastDot = baseName.find_last_of('.');
            if (lastDot == std::string::npos) {
                name = baseName;
                extension = std::string();
            }
            else if (lastDot == 0 && baseName.find('.', 1) == std::string::npos) {
                name = std::string();
                extension = toLower(baseName);
            }
            else {
                name = baseName.substr(0, lastDot);
                extension = toLower(baseName.substr(lastDot));
            }
        }
    }

    std::string File::extractBaseName(const std::string& filePath) {
        const size_t lastSlash = filePath.find_last_of("/\\");
        if (lastSlash == std::string::npos) {
            return filePath;
        }

        return filePath.substr(lastSlash + 1);
    }

    std::string File::toLower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char symbol) {
                return static_cast<char>(std::tolower(symbol));
            });
        return value;
    }
}
