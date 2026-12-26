#ifndef SCHOOL_COURSE_H
#define SCHOOL_COURSE_H

#include "models.h"

#include <optional>

namespace school {

Result addCourse(Database&, const Course&);
Result updateCourse(Database&, const Text& id, const Text& name, int credits, int capacity);
std::optional<CourseView> findCourse(const Database&, const Text& id);
Result removeCourse(Database&, const Text& id);

} // namespace school

#endif // SCHOOL_COURSE_H
