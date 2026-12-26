#include "enrollment.h"
#include "student.h"
#include "course.h"

#include <algorithm>

namespace school {

Result enroll(Database& db, const Text& studentId,
              const Text& courseId) {
    // 复用学生和课程管理模块的查询接口。
    if (!findStudent(db, studentId).has_value()) {
        return {Status::Rejected, "学号不存在，无法选课"};
    }

    const auto course = findCourse(db, courseId);
    if (!course.has_value()) {
        return {Status::Rejected, "课程号不存在，无法选课"};
    }

    // 同一学生不能重复选修同一课程，与是否录入成绩无关。
    for (const auto& enrollment : db.enrollments) {
        if (enrollment.studentId == studentId &&
            enrollment.courseId == courseId) {
            return {Status::Rejected, "该学生已选修此课程"};
        }
    }

    // 使用课程查询返回的实时已选人数检查容量。
    if (course->enrolled >= course->course.capacity) {
        return {Status::Rejected, "课程容量已满，无法选课"};
    }

    // 有先修课程时，必须查找当前学生对应的先修课程成绩。
    const Text& prerequisiteId = course->course.prerequisite;
    if (!prerequisiteId.empty()) {
        const auto prerequisite = std::find_if(
            db.enrollments.begin(), db.enrollments.end(),
            [&studentId, &prerequisiteId](const Enrollment& enrollment) {
                return enrollment.studentId == studentId &&
                       enrollment.courseId == prerequisiteId;
            });

        if (prerequisite == db.enrollments.end()) {
            return {Status::Rejected, "尚未选修先修课程"};
        }
        if (!prerequisite->score.has_value()) {
            return {Status::Rejected, "先修课程成绩尚未录入"};
        }
        if (*prerequisite->score < 60) {
            return {Status::Rejected, "先修课程未通过"};
        }
    }

    // 所有校验通过后才新增选课记录，成绩初始为空。
    Enrollment record{studentId, courseId, std::nullopt};
    db.enrollments.push_back(record);
    return {Status::Ok, "选课成功"};
}

} // namespace school
