#ifndef SCHOOL_REPORT_H
#define SCHOOL_REPORT_H

#include "models.h"

#include <array>
#include <cstddef>
#include <iosfwd>
#include <optional>
#include <vector>

namespace school {

int gradePoint(int score);

// Returns the unrounded GPA, or nullopt if there are no graded credits.
std::optional<double> calcGpa(const Database& db, const Text& studentId);
Text formatGpa(double gpa);

struct RankedStudent {
    std::size_t rank;
    Text studentId;
    Text name;
    double gpa;
};

// Bands are in descending score order, from 90-100 to below 60.
using ScoreBands = std::array<std::size_t, 5>;

std::vector<RankedStudent> rankStudents(const Database& db);
ScoreBands scoreBands(const Database& db, const Text& courseId);

void printRanking(std::ostream& output, const std::vector<RankedStudent>& ranking);
void printScoreBands(std::ostream& output, const ScoreBands& counts);

} // namespace school

#endif // SCHOOL_REPORT_H
