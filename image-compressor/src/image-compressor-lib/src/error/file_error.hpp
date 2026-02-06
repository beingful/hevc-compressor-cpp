#ifndef FILE_ERROR_H
#define FILE_ERROR_H

#include <system_error>

namespace Error {
    enum class FileErrorCode : int32_t {
        FileNameNotDefined = 1,
        FileNameNotImage = 2,
        FileEmpty = 3,
        FileNotRead = 4
    };

    class FileErrorCategory final : public std::error_category {
        public:
            static const FileErrorCategory& instance() noexcept {
                static FileErrorCategory category;

                return category;
            }
        
            const char* name() const noexcept {
                return "file_reader";
            }
        
            std::string message(int condition) const {
                FileErrorCode code = static_cast<FileErrorCode>(condition);

                std::string message;

                switch (code) {
                    case FileErrorCode::FileNameNotDefined:
                        message = "file name is not defined";
                        break;
                    case FileErrorCode::FileNameNotImage:
                        message = "file name is not a name of an image file";
                        break;
                    case FileErrorCode::FileEmpty:
                        message = "file is empty";
                        break;
                    case FileErrorCode::FileNotRead:
                        message = "file was not read properly";
                        break;
                    default:
                        message = "unknown file error";
                        break;
                }

                return message;
            }
        
        private:
            FileErrorCategory() = default;
    };

    class FileError final {
        public:
            static std::error_code fileNameNotDefined() {
                return std::error_code(
                    static_cast<int>(FileErrorCode::FileNameNotDefined),
                    FileErrorCategory::instance()
                );
            }

            static std::error_code fileNameNotImage() {
                return std::error_code(
                    static_cast<int>(FileErrorCode::FileNameNotImage),
                    FileErrorCategory::instance()
                );
            }

            static std::error_code fileEmpty() {
                return std::error_code(
                    static_cast<int>(FileErrorCode::FileEmpty),
                    FileErrorCategory::instance()
                );
            }

            static std::error_code fileNotRead() {
                return std::error_code(
                    static_cast<int>(FileErrorCode::FileNotRead),
                    FileErrorCategory::instance()
                );
            }
        
        private:
            FileError() = default;
    };
}

#endif

