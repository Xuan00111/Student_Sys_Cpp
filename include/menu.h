#ifndef SCHOOL_MENU_H
#define SCHOOL_MENU_H

#include <iosfwd>

namespace school {

struct Database;

void runMenu(Database& db, std::istream& input, std::ostream& output);

} // namespace school

#endif // SCHOOL_MENU_H
