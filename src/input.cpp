#include "input.h"

#include <charconv>
#include <istream>
#include <string_view>
#include <system_error>

namespace school {

bool readLine(std::istream& input, std::string& line) {
    return static_cast<bool>(std::getline(input, line));
}

InputStatus readInt(std::istream& input, int minimum, int maximum, int& value) {
    std::string line;
    if (!readLine(input, line)) {
        return InputStatus::EndOfInput;
    }

    constexpr std::string_view whitespace = " \t\r\n\f\v";
    std::string_view text = line;
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos) {
        return InputStatus::InvalidFormat;
    }
    const auto last = text.find_last_not_of(whitespace);
    text = text.substr(first, last - first + 1);

    // from_chars accepts a minus sign but requires a leading plus to be handled here.
    if (text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() == '-') {
            return InputStatus::InvalidFormat;
        }
    }

    int parsed = 0;
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, parsed);
    if (result.ptr != end || result.ec == std::errc::invalid_argument) {
        return InputStatus::InvalidFormat;
    }
    if (result.ec == std::errc::result_out_of_range || parsed < minimum || parsed > maximum) {
        return InputStatus::OutOfRange;
    }

    value = parsed;
    return InputStatus::Ok;
}

bool readConfirmation(std::istream& input) {
    std::string line;
    return readLine(input, line) && line == "y";
}

} // namespace school
