#include "report.h"

#include <algorithm>
#include <iomanip>
#include <locale>
#include <ostream>
#include <sstream>

namespace school {

int gradePoint(int score) {
    if (score >= 90) {
        return 4;
    }
    if (score >= 80) {
        return 3;
    }
    if (score >= 70) {
        return 2;
    }
    if (score >= 60) {
        return 1;
    }
    return 0;
}

std::optional<double> calcGpa(const Database& db, const Text& studentId) {
    long long gradedCredits = 0;
    long long weightedPoints = 0;
    for (const Enrollment& enrollment : db.enrollments) {
        if (enrollment.studentId != studentId || !enrollment.score.has_value()) {
            continue;
        }

        const auto course = std::find_if(db.courses.begin(), db.courses.end(),
            [&enrollment](const Course& candidate) { return candidate.id == enrollment.courseId; });
        if (course == db.courses.end() || course->credits <= 0) {
            continue;
        }

        gradedCredits += course->credits;
        weightedPoints += static_cast<long long>(course->credits) * gradePoint(*enrollment.score);
    }

    if (gradedCredits == 0) {
        return std::nullopt;
    }
    return static_cast<double>(weightedPoints) / static_cast<double>(gradedCredits);
}

Text formatGpa(double gpa) {
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::fixed << std::setprecision(2) << gpa;
    return output.str();
}

std::vector<RankedStudent> rankStudents(const Database& db) {
    std::vector<RankedStudent> ranking;
    for (const Student& student : db.students) {
        const auto gpa = calcGpa(db, student.id);
        if (gpa.has_value()) {
            ranking.push_back({0, student.id, student.name, *gpa});
        }
    }

    std::sort(ranking.begin(), ranking.end(), [](const RankedStudent& left, const RankedStudent& right) {
        if (left.gpa != right.gpa) {
            return left.gpa > right.gpa;
        }
        return left.studentId < right.studentId;
    });

    std::size_t rank = 1;
    for (RankedStudent& student : ranking) {
        student.rank = rank++;
    }
    return ranking;
}

ScoreBands scoreBands(const Database& db, const Text& courseId) {
    ScoreBands counts{};
    for (const Enrollment& enrollment : db.enrollments) {
        if (enrollment.courseId == courseId && enrollment.score.has_value()) {
            const auto points = static_cast<std::size_t>(gradePoint(*enrollment.score));
            ++counts[counts.size() - 1 - points];
        }
    }
    return counts;
}

void printRanking(std::ostream& output, const std::vector<RankedStudent>& ranking) {
    output << "名次\t学号\t姓名\tGPA\n";
    for (const RankedStudent& student : ranking) {
        output << student.rank << '\t' << student.studentId << '\t' << student.name << '\t'
               << formatGpa(student.gpa) << '\n';
    }
}

void printScoreBands(std::ostream& output, const ScoreBands& counts) {
    constexpr std::array labels{"90～100", "80～89", "70～79", "60～69", "60 以下"};
    for (std::size_t index = 0; index < labels.size(); ++index) {
        output << labels[index] << ' ' << counts[index] << '\n';
    }
}

} // namespace school
