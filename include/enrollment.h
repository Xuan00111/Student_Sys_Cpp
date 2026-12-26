#ifndef SCHOOL_ENROLLMENT_H
#define SCHOOL_ENROLLMENT_H

#include "models.h"

namespace school {

Result enroll(Database&, const Text& studentId, const Text& courseId);
Result dropCourse(Database&, const Text& studentId, const Text& courseId, bool confirmed);

} // namespace school

#endif // SCHOOL_ENROLLMENT_H
