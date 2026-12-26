#include "menu.h"

#include "input.h"

#include <initializer_list>
#include <iterator>
#include <ostream>

namespace school {
namespace {

struct Submenu {
    const char* title;
    std::initializer_list<const char*> actions;
};

constexpr Submenu submenus[] = {
    {"学生管理", {"录入学生", "删除学生", "修改学生", "查询学生"}},
    {"课程管理", {"录入课程", "删除课程", "修改课程", "查询课程"}},
    {"选课与退课", {"选课", "退课"}},
    {"成绩录入", {"录入或修改成绩"}},
    {"统计报表", {"个人 GPA", "学生排名", "课程分数段"}},
    {"文件管理", {"手动保存", "重新加载"}},
};

void showInputError(std::ostream& output, InputStatus status, int minimum, int maximum) {
    if (status == InputStatus::InvalidFormat) {
        output << "输入格式错误，请输入整数编号。\n";
    } else {
        output << "编号超出范围，请输入 " << minimum << " 到 " << maximum << "。\n";
    }
}

// A false result stops navigation when the input stream ends.
bool runSubmenu(const Submenu& submenu, std::istream& input, std::ostream& output) {
    const int lastAction = static_cast<int>(submenu.actions.size());
    while (true) {
        output << "\n=== " << submenu.title << " ===\n";
        int number = 1;
        for (const char* action : submenu.actions) {
            output << number++ << ". " << action << '\n';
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

        output << "[待实现] " << submenu.actions.begin()[choice - 1] << '\n';
    }
}

} // namespace

void runMenu(Database&, std::istream& input, std::ostream& output) {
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
        if (choice == exitChoice || !runSubmenu(submenus[choice - 1], input, output)) {
            return;
        }
    }
}

} // namespace school
