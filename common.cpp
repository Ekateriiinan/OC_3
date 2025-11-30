#include "common.h"
#include <cctype>

bool checkFirstLetterUppercase(const std::string &text) {
    if (text.empty()) {
        return false;
    }
    return std::isupper(static_cast<unsigned char>(text[0]));
}