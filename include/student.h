#ifndef SCHOOL_STUDENT_H
#define SCHOOL_STUDENT_H

#include "models.h"

#include <optional>
#include <vector>

namespace school {

Result addStudent(Database&, const Student&);
Result updateStudent(Database&, const Text& id, const Text& name, const Text& type);
std::optional<StudentView> findStudent(const Database&, const Text& id);
std::vector<StudentView> searchByName(const Database&, const Text& fragment);
Result removeStudent(Database&, const Text& id, bool confirmed);

} // namespace school

#endif // SCHOOL_STUDENT_H
