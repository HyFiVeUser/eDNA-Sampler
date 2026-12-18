#include "is_number.h"

/**
 * helper to check if a string is a number without additional characters
 */
bool isNumber(String input) {
    bool foundDot = false;
    for (char c : input) {
        if (isDigit(c)) {
            // digits are allowed
            continue;
        }
        if (c == '.' && !foundDot) {
            // only one dot is allowed in floats
            foundDot = true;
            continue;
        }
        // otherwise this is not a number
        return false;
    }
    // all characters are ok so this is a number
    return true;
}
