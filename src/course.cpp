#include "course.h"

#include <algorithm>
#include <string_view>

namespace school {

namespace {

// 判断课程名称是否为空或全部由空白字符组成。
bool isBlank(std::string_view name) {
    const std::string_view blanks[] = {
        " ", "\t", "\n", "\r", "\v", "\f",
        u8"\u0085", u8"\u00A0", u8"\u1680", u8"\u2000", u8"\u2001",
        u8"\u2002", u8"\u2003", u8"\u2004", u8"\u2005", u8"\u2006",
        u8"\u2007", u8"\u2008", u8"\u2009", u8"\u200A", u8"\u2028",
        u8"\u2029", u8"\u202F", u8"\u205F", u8"\u3000"
    };

    while (!name.empty()) {
        bool matched = false;
        for (auto blank : blanks) {
            if (name.substr(0, blank.size()) == blank) {
                name.remove_prefix(blank.size());
                matched = true;
                break;
            }
        }
        if (!matched) {
            return false;
        }
    }
    return true;
}

// 课程录入和后续修改可以共用名称、学分及容量校验。
Result validateCourseFields(const Text& name, int credits, int capacity) {
    if (isBlank(name)) {
        return {Status::Rejected, "课程名称不能为空或全部为空白字符"};
    }
    if (name.find(',') != Text::npos) {
        return {Status::Rejected, "课程名称不能包含英文逗号"};
    }
    if (name.find_first_of("\r\n") != Text::npos ||
        name.find(u8"\u0085") != Text::npos ||
        name.find(u8"\u2028") != Text::npos ||
        name.find(u8"\u2029") != Text::npos) {
        return {Status::Rejected, "课程名称不能包含换行符"};
    }
    if (credits < 1 || credits > 6) {
        return {Status::Rejected, "学分必须为1至6的整数"};
    }
    if (capacity < 1 || capacity > 200) {
        return {Status::Rejected, "课程容量必须为1至200的整数"};
    }

    return {Status::Ok, ""};
}

// 根据选课记录实时统计课程的已选人数。
int countEnrolled(const Database& db, const Text& id) {
    int enrolled = 0;
    for (const auto& enrollment : db.enrollments) {
        if (enrollment.courseId == id) {
            ++enrolled;
        }
    }
    return enrolled;
}

} // namespace

Result addCourse(Database& db, const Course& course) {
    // 课程号必须为两位大写英文字母加三位数字。
    if (course.id.size() != 5) {
        return {Status::Rejected, "课程号长度必须为5位"};
    }
    for (int i = 0; i < 2; ++i) {
        if (course.id[i] < 'A' || course.id[i] > 'Z') {
            return {Status::Rejected, "课程号前两位必须为大写英文字母"};
        }
    }
    for (int i = 2; i < 5; ++i) {
        if (course.id[i] < '0' || course.id[i] > '9') {
            return {Status::Rejected, "课程号后三位必须为数字"};
        }
    }

    // 检查课程号是否重复。
    for (const auto& existing : db.courses) {
        if (existing.id == course.id) {
            return {Status::Rejected, "课程号已存在，不能重复录入"};
        }
    }

    const Result validation =
        validateCourseFields(course.name, course.credits, course.capacity);
    if (validation.status != Status::Ok) {
        return validation;
    }

    // 先修课程可以为空，否则必须是已有的其他课程。
    if (!course.prerequisite.empty()) {
        if (course.prerequisite == course.id) {
            return {Status::Rejected, "课程不能将自身设置为先修课程"};
        }

        bool found = false;
        for (const auto& existing : db.courses) {
            if (existing.id == course.prerequisite) {
                found = true;
                break;
            }
        }
        if (!found) {
            return {Status::Rejected, "先修课程不存在"};
        }
    }

    // 所有校验通过后才将课程写入数据库。
    db.courses.push_back(course);
    return {Status::Ok, "课程录入成功"};
}

Result updateCourse(Database& db, const Text& id,
                    const Text& name, int credits, int capacity) {
    for (auto& course : db.courses) {
        if (course.id != id) {
            continue;
        }

        const Result validation = validateCourseFields(name, credits, capacity);
        if (validation.status != Status::Ok) {
            return validation;
        }

        // 新容量不能小于当前已选人数，等于已选人数时允许修改。
        if (capacity < countEnrolled(db, course.id)) {
            return {Status::Rejected, "课程容量不能小于当前已选人数"};
        }

        // 所有检查通过后才修改名称、学分和容量。
        Text newName = name;
        course.name.swap(newName);
        course.credits = credits;
        course.capacity = capacity;
        return {Status::Ok, "课程信息修改成功"};
    }

    return {Status::Rejected, "课程号不存在，无法修改课程信息"};
}

std::optional<CourseView> findCourse(const Database& db, const Text& id) {
    for (const auto& course : db.courses) {
        if (course.id != id) {
            continue;
        }

        return CourseView{course, countEnrolled(db, course.id)};
    }

    return std::nullopt;
}

Result removeCourse(Database& db, const Text& id) {
    // 按课程号精确查找待删除课程。
    auto course = std::find_if(db.courses.begin(), db.courses.end(),
        [&id](const Course& item) {
            return item.id == id;
        });

    if (course == db.courses.end()) {
        return {Status::Rejected, "课程号不存在，无法删除课程"};
    }

    // 存在任何选课记录时均禁止删除，与是否录入成绩无关。
    if (countEnrolled(db, course->id) > 0) {
        return {Status::Rejected, "课程存在选课记录，请先处理相关选课记录"};
    }

    // 被其他课程作为先修课程引用时禁止删除。
    for (const auto& other : db.courses) {
        if (other.id != course->id && other.prerequisite == course->id) {
            return {Status::Rejected, "该课程是其他课程的先修课程，无法删除"};
        }
    }

    // 所有检查通过后仅删除当前课程，不修改其他数据。
    db.courses.erase(course);
    return {Status::Ok, "课程删除成功"};
}

} // namespace school
