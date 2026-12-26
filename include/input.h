#ifndef SCHOOL_INPUT_H
#define SCHOOL_INPUT_H

#include <iosfwd>
#include <string>

namespace school {

enum class InputStatus { Ok, InvalidFormat, OutOfRange, EndOfInput };

bool readLine(std::istream& input, std::string& line);

// Reads one decimal integer in the inclusive range. Updates value only on success.
InputStatus readInt(std::istream& input, int minimum, int maximum, int& value);

// Returns true only when the entire line is a lowercase y.
bool readConfirmation(std::istream& input);

} // namespace school

#endif // SCHOOL_INPUT_H
