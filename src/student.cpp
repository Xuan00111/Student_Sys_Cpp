#include "student.h"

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

    if (isBlank(student.name)) {
        return {Status::Rejected, "姓名不能为空或全部为空白字符"};
    }
    if (student.name.find(',') != Text::npos) {
        return {Status::Rejected, "姓名不能包含英文逗号"};
    }
    if (student.name.find_first_of("\r\n") != Text::npos ||
        student.name.find(u8"\u0085") != Text::npos ||
        student.name.find(u8"\u2028") != Text::npos ||
        student.name.find(u8"\u2029") != Text::npos) {
        return {Status::Rejected, "姓名不能包含换行符"};
    }

    if (student.type != "本科" && student.type != "研究生" &&
        student.type != "助教") {
        return {Status::Rejected, "学生类型只能为本科、研究生或助教"};
    }

    // 所有校验通过后才修改数据库。
    db.students.push_back(student);
    return {Status::Ok, "学生录入成功"};
}

} // namespace school
