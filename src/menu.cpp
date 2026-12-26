#include "menu.h"

#include "course.h"
#include "enrollment.h"
#include "grade.h"
#include "input.h"
#include "report.h"
#include "storage.h"
#include "student.h"

#include <initializer_list>
#include <iterator>
#include <limits>
#include <ostream>
#include <sstream>

namespace school {
namespace {

struct MenuContext {
    Database& db;
    const std::filesystem::path& directory;
    std::istream& input;
    std::ostream& output;

    bool text(const char* prompt, Text& value) {
        output << prompt << std::flush;
        return readLine(input, value);
    }

    bool number(const char* prompt, int& value, bool keepOnBlank = false) {
        Text line;
        if (!text(prompt, line)) {
            return false;
        }
        if (keepOnBlank && line.empty()) {
            return true;
        }
        std::istringstream field(line + '\n');
        const auto status = readInt(field, std::numeric_limits<int>::min(),
                                    std::numeric_limits<int>::max(), value);
        if (status != InputStatus::Ok) {
            output << (status == InputStatus::OutOfRange ? "整数超出可表示范围。\n"
                                                        : "输入格式错误，请输入整数。\n");
            return false;
        }
        return true;
    }

    void show(const Result& result) {
        output << result.message << '\n';
    }
};

void printStudent(std::ostream& output, const StudentView& view) {
    output << "学号：" << view.student.id << "　姓名：" << view.student.name
           << "　类型：" << view.student.type << '\n';
    output << "已选课程：\n";
    if (view.courses.empty()) {
        output << "暂无选课。\n";
    }
    for (const Course& course : view.courses) {
        output << course.id << ' ' << course.name << '\n';
    }
}

void printCourse(std::ostream& output, const CourseView& view) {
    const Course& course = view.course;
    output << "课程号：" << course.id << "　课程名称：" << course.name
           << "　学分：" << course.credits << "　容量：" << course.capacity
           << "　已选人数：" << view.enrolled
           << "　先修课：" << (course.prerequisite.empty() ? "无" : course.prerequisite) << '\n';
}

void addStudentAction(MenuContext& menu) {
    Student student;
    if (menu.text("学号：", student.id) && menu.text("姓名：", student.name)
        && menu.text("类型（本科/研究生/助教）：", student.type)) {
        menu.show(addStudent(menu.db, student));
    }
}

void removeStudentAction(MenuContext& menu) {
    Text id;
    if (!menu.text("学号：", id)) {
        return;
    }
    const auto result = removeStudent(menu.db, id, false);
    if (result.status != Status::NeedConfirm) {
        menu.show(result);
        return;
    }
    const auto view = findStudent(menu.db, id);
    if (view) {
        printStudent(menu.output, *view);
    }
    menu.output << "删除将同时移除该生的选课和成绩。输入小写 y 确认：" << std::flush;
    if (readConfirmation(menu.input)) {
        menu.show(removeStudent(menu.db, id, true));
    } else {
        menu.output << "已取消删除。\n";
    }
}

void updateStudentAction(MenuContext& menu) {
    Text id, name, type;
    if (!menu.text("学号：", id)) {
        return;
    }
    const auto view = findStudent(menu.db, id);
    if (!view) {
        menu.output << "未找到该学生。\n";
        return;
    }
    printStudent(menu.output, *view);
    if (menu.text("新姓名（留空保留）：", name) && menu.text("新类型（留空保留）：", type)) {
        menu.show(updateStudent(menu.db, id, name.empty() ? view->student.name : name,
                               type.empty() ? view->student.type : type));
    }
}

void queryStudentAction(MenuContext& menu) {
    int mode = 0;
    Text search;
    if (!menu.number("查询方式（1. 学号，2. 姓名片段）：", mode)) {
        return;
    }
    if (mode == 1) {
        if (!menu.text("学号：", search)) {
            return;
        }
        const auto view = findStudent(menu.db, search);
        if (view) {
            printStudent(menu.output, *view);
        } else {
            menu.output << "未找到该学生。\n";
        }
    } else if (mode == 2) {
        if (!menu.text("姓名片段：", search)) {
            return;
        }
        if (search.empty()) {
            menu.output << "姓名片段不能为空。\n";
            return;
        }
        const auto matches = searchByName(menu.db, search);
        if (matches.empty()) {
            menu.output << "未找到匹配的学生。\n";
        }
        for (const auto& view : matches) {
            printStudent(menu.output, view);
        }
    } else {
        menu.output << "编号超出范围，请输入 1 或 2。\n";
    }
}

void addCourseAction(MenuContext& menu) {
    Course course{};
    if (menu.text("课程号：", course.id) && menu.text("课程名称：", course.name)
        && menu.number("学分：", course.credits) && menu.number("容量：", course.capacity)
        && menu.text("先修课号（可留空）：", course.prerequisite)) {
        menu.show(addCourse(menu.db, course));
    }
}

void removeCourseAction(MenuContext& menu) {
    Text id;
    if (menu.text("课程号：", id)) {
        menu.show(removeCourse(menu.db, id));
    }
}

void updateCourseAction(MenuContext& menu) {
    Text id, name;
    if (!menu.text("课程号：", id)) {
        return;
    }
    const auto view = findCourse(menu.db, id);
    if (!view) {
        menu.output << "未找到该课程。\n";
        return;
    }
    printCourse(menu.output, *view);
    int credits = view->course.credits;
    int capacity = view->course.capacity;
    if (menu.text("新课程名称（留空保留）：", name)
        && menu.number("新学分（留空保留）：", credits, true)
        && menu.number("新容量（留空保留）：", capacity, true)) {
        menu.show(updateCourse(menu.db, id, name.empty() ? view->course.name : name, credits, capacity));
    }
}

void queryCourseAction(MenuContext& menu) {
    Text id;
    if (!menu.text("课程号：", id)) {
        return;
    }
    const auto view = findCourse(menu.db, id);
    if (view) {
        printCourse(menu.output, *view);
    } else {
        menu.output << "未找到该课程。\n";
    }
}

void enrollAction(MenuContext& menu) {
    Text studentId, courseId;
    if (menu.text("学号：", studentId) && menu.text("课程号：", courseId)) {
        menu.show(enroll(menu.db, studentId, courseId));
    }
}

void dropCourseAction(MenuContext& menu) {
    Text studentId, courseId;
    if (!menu.text("学号：", studentId) || !menu.text("课程号：", courseId)) {
        return;
    }
    const auto result = dropCourse(menu.db, studentId, courseId, false);
    if (result.status != Status::NeedConfirm) {
        menu.show(result);
        return;
    }
    menu.show(result);
    menu.output << "退课将同时移除成绩。输入小写 y 确认：" << std::flush;
    if (readConfirmation(menu.input)) {
        menu.show(dropCourse(menu.db, studentId, courseId, true));
    } else {
        menu.output << "已取消退课。\n";
    }
}

void gradeAction(MenuContext& menu) {
    Text studentId, courseId;
    int score = 0;
    if (menu.text("学号：", studentId) && menu.text("课程号：", courseId)
        && menu.number("成绩（0 到 100）：", score)) {
        menu.show(setScore(menu.db, studentId, courseId, score));
    }
}

void gpaAction(MenuContext& menu) {
    Text id;
    if (!menu.text("学号：", id)) {
        return;
    }
    if (!findStudent(menu.db, id)) {
        menu.output << "未找到该学生。\n";
        return;
    }
    const auto gpa = calcGpa(menu.db, id);
    if (gpa) {
        menu.output << "个人 GPA：" << formatGpa(*gpa) << '\n';
    } else {
        menu.output << "该学生暂无成绩。\n";
    }
}

void rankingAction(MenuContext& menu) {
    const auto ranking = rankStudents(menu.db);
    if (ranking.empty()) {
        menu.output << "暂无可排名的学生。\n";
    } else {
        printRanking(menu.output, ranking);
    }
}

void bandsAction(MenuContext& menu) {
    Text id;
    if (!menu.text("课程号：", id)) {
        return;
    }
    if (!findCourse(menu.db, id)) {
        menu.output << "未找到该课程。\n";
        return;
    }
    printScoreBands(menu.output, scoreBands(menu.db, id));
}

void saveFromMenu(MenuContext& menu) {
    menu.output << (saveAll(menu.db, menu.directory, menu.output) ? "保存成功。\n" : "保存失败。\n");
}

void reloadFromMenu(MenuContext& menu) {
    menu.output << (loadAll(menu.db, menu.directory, menu.output) ? "重新加载成功。\n"
                                                                : "重新加载失败，已保留当前数据。\n");
}

struct MenuAction {
    const char* title;
    void (*handler)(MenuContext&);
};

struct Submenu {
    const char* title;
    std::initializer_list<MenuAction> actions;
};

constexpr Submenu submenus[] = {
    {"学生管理", {{"录入学生", addStudentAction}, {"删除学生", removeStudentAction},
                  {"修改学生", updateStudentAction}, {"查询学生", queryStudentAction}}},
    {"课程管理", {{"录入课程", addCourseAction}, {"删除课程", removeCourseAction},
                  {"修改课程", updateCourseAction}, {"查询课程", queryCourseAction}}},
    {"选课与退课", {{"选课", enrollAction}, {"退课", dropCourseAction}}},
    {"成绩录入", {{"录入或修改成绩", gradeAction}}},
    {"统计报表", {{"个人 GPA", gpaAction}, {"学生排名", rankingAction}, {"课程分数段", bandsAction}}},
    {"文件管理", {{"手动保存", saveFromMenu}, {"重新加载", reloadFromMenu}}},
};

void showInputError(std::ostream& output, InputStatus status, int minimum, int maximum) {
    if (status == InputStatus::InvalidFormat) {
        output << "输入格式错误，请输入整数编号。\n";
    } else {
        output << "编号超出范围，请输入 " << minimum << " 到 " << maximum << "。\n";
    }
}

// A false result stops navigation when the input stream ends.
bool runSubmenu(const Submenu& submenu, MenuContext& menu) {
    auto& input = menu.input;
    auto& output = menu.output;
    const int lastAction = static_cast<int>(submenu.actions.size());
    while (true) {
        output << "\n=== " << submenu.title << " ===\n";
        int number = 1;
        for (const MenuAction& action : submenu.actions) {
            output << number++ << ". " << action.title << '\n';
        }
        output << "0. 返回上一级\n请选择：" << std::flush;

        int choice = 0;
        const InputStatus status = readInt(input, 0, lastAction, choice);
        if (status == InputStatus::EndOfInput) {
            return false;
        }
        if (status != InputStatus::Ok) {
            showInputError(output, status, 0, lastAction);
            return true;
        }
        if (choice == 0) {
            return true;
        }

        const MenuAction& action = submenu.actions.begin()[choice - 1];
        action.handler(menu);
    }
}

} // namespace

void runMenu(Database& db, const std::filesystem::path& dataDirectory,
             std::istream& input, std::ostream& output) {
    MenuContext menu{db, dataDirectory, input, output};
    constexpr int exitChoice = static_cast<int>(std::size(submenus)) + 1;
    while (true) {
        output << "\n=== 主菜单 ===\n";
        int number = 1;
        for (const Submenu& submenu : submenus) {
            output << number++ << ". " << submenu.title << '\n';
        }
        output << exitChoice << ". 退出\n请选择：" << std::flush;

        int choice = 0;
        const InputStatus status = readInt(input, 1, exitChoice, choice);
        if (status == InputStatus::EndOfInput) {
            return;
        }
        if (status != InputStatus::Ok) {
            showInputError(output, status, 1, exitChoice);
            continue;
        }
        if (choice == exitChoice || !runSubmenu(submenus[choice - 1], menu)) {
            return;
        }
    }
}

} // namespace school
