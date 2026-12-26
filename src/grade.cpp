#include "grade.h"

namespace school {

Result setScore(Database& db, const Text& studentId, const Text& courseId, int score) {
    if (score < 0 || score > 100) {
        return {Status::Rejected, "成绩必须是 0 到 100 的整数。"};
    }

    for (Enrollment& enrollment : db.enrollments) {
        if (enrollment.studentId == studentId && enrollment.courseId == courseId) {
            enrollment.score = score;
            return {Status::Ok, "成绩已更新。"};
        }
    }

    return {Status::Rejected, "未找到该学生的选课记录。"};
}

} // namespace school
