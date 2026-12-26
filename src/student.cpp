#include "student.h"

#include <algorithm>
#include <string_view>

namespace school {

namespace {

// 判断姓名是否为空或全部由空白字符组成（包括 UTF-8 全角空格等）。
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

// 录入和修改共用姓名、学生类型的校验规则。
Result validateStudentFields(const Text& name, const Text& type) {
    if (isBlank(name)) {
        return {Status::Rejected, "姓名不能为空或全部为空白字符"};
    }
    if (name.find(',') != Text::npos) {
        return {Status::Rejected, "姓名不能包含英文逗号"};
    }
    if (name.find_first_of("\r\n") != Text::npos ||
        name.find(u8"\u0085") != Text::npos ||
        name.find(u8"\u2028") != Text::npos ||
        name.find(u8"\u2029") != Text::npos) {
        return {Status::Rejected, "姓名不能包含换行符"};
    }

    if (type != "本科" && type != "研究生" &&
        type != "助教") {
        return {Status::Rejected, "学生类型只能为本科、研究生或助教"};
    }

    return {Status::Ok, ""};
}

// 根据选课记录构造学生查询结果，只关联该学生的课程。
StudentView makeStudentView(const Database& db, const Student& student) {
    StudentView view{student, {}};

    for (const auto& enrollment : db.enrollments) {
        if (enrollment.studentId != student.id) {
            continue;
        }

        for (const auto& course : db.courses) {
            if (course.id == enrollment.courseId) {
                view.courses.push_back(course);
                break;
            }
        }
    }

    return view;
}

} // namespace

Result addStudent(Database& db, const Student& student) {
    // 学号按字符串校验，不转换为整数，因此保留前导零。
    if (student.id.size() < 6 || student.id.size() > 10) {
        return {Status::Rejected, "学号长度必须为6至10位"};
    }

    for (char ch : student.id) {
        if (ch < '0' || ch > '9') {
            return {Status::Rejected, "学号只能包含数字"};
        }
    }

    // 检查学号是否已经存在。
    for (const auto& existing : db.students) {
        if (existing.id == student.id) {
            return {Status::Rejected, "学号已存在，不能重复录入"};
        }
    }

    const Result validation = validateStudentFields(student.name, student.type);
    if (validation.status != Status::Ok) {
        return validation;
    }

    // 所有校验通过后才修改数据库。
    db.students.push_back(student);
    return {Status::Ok, "学生录入成功"};
}

Result updateStudent(Database& db, const Text& id,
                     const Text& name, const Text& type) {
    for (auto& student : db.students) {
        if (student.id != id) {
            continue;
        }

        const Result validation = validateStudentFields(name, type);
        if (validation.status != Status::Ok) {
            return validation;
        }

        // 先保存新值，全部校验通过后再修改姓名和类型。
        Text newName = name;
        Text newType = type;
        student.name.swap(newName);
        student.type.swap(newType);
        return {Status::Ok, "学生信息修改成功"};
    }

    return {Status::Rejected, "学号不存在，无法修改学生信息"};
}

std::optional<StudentView> findStudent(const Database& db, const Text& id) {
    for (const auto& student : db.students) {
        if (student.id == id) {
            return makeStudentView(db, student);
        }
    }

    return std::nullopt;
}

std::vector<StudentView> searchByName(const Database& db,
                                      const Text& fragment) {
    std::vector<StudentView> results;

    if (isBlank(fragment)) {
        return results;
    }

    // 姓名包含指定片段即匹配，保留所有符合条件的学生。
    for (const auto& student : db.students) {
        if (student.name.find(fragment) != Text::npos) {
            results.push_back(makeStudentView(db, student));
        }
    }

    return results;
}

Result removeStudent(Database& db, const Text& id,
                     bool confirmed) {
    // 先按学号精确查找学生。
    auto student = std::find_if(db.students.begin(), db.students.end(),
        [&id](const Student& item) {
            return item.id == id;
        });

    if (student == db.students.end()) {
        return {Status::Rejected, "学号不存在，无法删除学生"};
    }

    // 无论是否选课，都必须先确认；未确认时不修改数据库。
    if (!confirmed) {
        return {Status::NeedConfirm,
                "确认删除该学生及其全部选课、成绩记录吗？请输入 y 确认。"};
    }

    // 保存学号，避免删除记录时引用失效。
    const Text studentId = student->id;

    // 删除该学生的全部选课记录，包括已录入成绩的记录。
    // 已选人数由选课记录统计，因此无需修改课程容量。
    db.enrollments.erase(
        std::remove_if(db.enrollments.begin(), db.enrollments.end(),
            [&studentId](const Enrollment& enrollment) {
                return enrollment.studentId == studentId;
            }),
        db.enrollments.end());

    // 最后删除学生档案，其他学生和课程不受影响。
    db.students.erase(student);
    return {Status::Ok, "学生及其全部选课记录删除成功"};
}

} // namespace school
