#ifndef SCHOOL_GRADE_H
#define SCHOOL_GRADE_H

#include "models.h"

namespace school {

Result setScore(Database& db, const Text& studentId, const Text& courseId, int score);

// Prevent accidental truncation of a floating-point score to int.
Result setScore(Database&, const Text&, const Text&, double) = delete;

} // namespace school

#endif // SCHOOL_GRADE_H
