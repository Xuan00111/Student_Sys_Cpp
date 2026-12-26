#include "models.h"

#include <iostream>

int main() {
    school::Database db;
    std::cout << "Student system started with " << db.students.size() << " students.\n";
    return 0;
}
