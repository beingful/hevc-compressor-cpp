#ifndef ERROR_H
#define ERROR_H

#include <system_error>

namespace Error {
    class Error final {
        public:
            Error(const std::error_code code, const std::string context)
                : _code(code), _context(std::move(context)) {}
        
            static const Error fromErrno(const int32_t errorNumber, const std::string context) {
                std::error_code code(errorNumber, std::generic_category());

                return Error(code, std::move(context));
            }
        
            const std::error_code& code() const noexcept {
                return _code;
            }
                
            const std::string& context() const noexcept {
                return _context;
            }
                
            bool isSystemError() const noexcept {
                return _code.category() == std::generic_category();
            }

            const std::string toString() const {
                std::string result = "Error: ";
            
                if (_context.empty()) {
                    result += _context;
                    result += ": ";
                }
            
                result += _code.message();
                result += " (";
                result += _code.category().name();
                result += ":";
                result += std::to_string(_code.value());
                result += ")";
            
                return result;
            }
        
        private:
            const std::error_code _code;
            const std::string _context;
    }; 
}

#endif