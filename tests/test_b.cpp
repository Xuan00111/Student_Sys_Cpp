#include "grade.h"
#include "report.h"
#include "storage.h"

#include <chrono>
#include <cmath>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using namespace school;

void require(bool passed, const std::string& message) {
    if (!passed) {
        throw std::runtime_error(message);
    }
}

class TempDirectory {
public:
    TempDirectory() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int attempt = 0; attempt < 100; ++attempt) {
            path = fs::temp_directory_path() /
                   ("student-sys-test-b-" + std::to_string(stamp) + "-" + std::to_string(attempt));
            if (fs::create_directory(path)) {
                return;
            }
        }
        throw std::runtime_error("Could not create a temporary data directory");
    }

    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;

    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path, error);
    }

    fs::path path;
};

void writeFixture(const fs::path& path, const char* contents) {
    std::ofstream output(path, std::ios::binary);
    output << contents;
    output.close();
    require(static_cast<bool>(output), "Could not write fixture " + path.filename().string());
}

void testReports() {
    Database db;
    db.students = {{"001235", "周可", "本科"}, {"001234", "林一", "本科"},
                   {"001236", "沈宁", "研究生"}, {"001237", "宋禾", "助教"}};
    db.courses = {{"CS101", "程序设计", 3, 30, ""}, {"CS102", "数据结构", 2, 20, "CS101"},
                  {"MA101", "离散数学", 6, 25, ""}};
    db.enrollments = {{"001235", "CS101", 90}, {"001235", "CS102", 70},
                      {"001234", "CS101", 90}, {"001234", "CS102", 70},
                      {"001234", "MA101", std::nullopt}, {"001236", "CS101", 0},
                      {"001237", "CS101", std::nullopt}};

    const auto gpa = calcGpa(db, "001234");
    require(gpa && std::abs(*gpa - 3.2) < 1e-12 && formatGpa(*gpa) == "3.20",
            "Weighted GPA must be 3.20 with the ungraded course excluded");
    require(!calcGpa(db, "001237"), "An ungraded student must have no GPA");
    db.enrollments[4].score = 0;
    const auto withZero = calcGpa(db, "001234");
    require(withZero && formatGpa(*withZero) == "1.45", "A zero score must contribute its credits");
    db.enrollments[4].score.reset();

    const auto ranking = rankStudents(db);
    require(ranking.size() == 3, "Ranking must include the zero score and exclude the ungraded student");
    require(ranking[0].rank == 1 && ranking[0].studentId == "001234" &&
            ranking[1].rank == 2 && ranking[1].studentId == "001235" &&
            ranking[0].gpa == ranking[1].gpa, "Equal GPAs must be sorted by student ID");
    require(ranking[2].rank == 3 && ranking[2].studentId == "001236" && ranking[2].gpa == 0.0,
            "The zero GPA must remain in the ranking");
    const auto bands = scoreBands(db, "CS101");
    require(bands == ScoreBands{2, 0, 0, 0, 1}, "Score bands must distinguish empty scores from zero");
}

void testPersistence() {
    const TempDirectory directory;
    writeFixture(directory.path / "students.txt", "001234,林一,本科\n坏行\n001235,周可,本科\n");
    writeFixture(directory.path / "courses.txt",
                 "CS101,程序设计,3,30,\nCS999,坏记录,abc,30,\nCS102,数据结构,2,20,CS101\n");
    writeFixture(directory.path / "enrollments.txt",
                 "001234,CS101,90\n001234,CS102,7.5\n001234,CS102,\n001235,CS101,0\n");

    {
        Database db;
        std::ostringstream diagnostics;
        require(loadAll(db, directory.path, diagnostics), "Load should succeed despite malformed rows");
        require(db.students.size() == 2 && db.students[1].id == "001235" &&
                db.courses.size() == 2 && db.courses[1].id == "CS102" &&
                db.enrollments.size() == 3 && !db.enrollments[1].score && db.enrollments[2].score == 0,
                "Valid rows after malformed rows must still be loaded");
        const auto warnings = diagnostics.str();
        for (const auto* expected : {"students.txt 第 2 行：字段数", "courses.txt 第 2 行：学分",
                                     "enrollments.txt 第 2 行：成绩"}) {
            require(warnings.find(expected) != std::string::npos, "Missing bad-row diagnostic");
        }
        require(setScore(db, "001234", "CS101", 95).status == Status::Ok,
                "Fixture grade update should succeed");
        require(saveAll(db, directory.path, diagnostics), "Could not save updated fixture data");
    }

    Database restarted;
    std::ostringstream diagnostics;
    require(loadAll(restarted, directory.path, diagnostics) && diagnostics.str().empty(),
            "Fresh load should restore the saved data without warnings");
    require(restarted.students.size() == 2 && restarted.students[0].id == "001234" &&
            restarted.students[0].name == "林一", "Restart must restore UTF-8 names and leading zeros");
    require(restarted.courses.size() == 2 && restarted.courses[0].prerequisite.empty() &&
            restarted.courses[1].prerequisite == "CS101", "Restart must restore optional prerequisites");
    require(restarted.enrollments.size() == 3 && restarted.enrollments[0].score == 95 &&
            !restarted.enrollments[1].score && restarted.enrollments[2].score == 0,
            "Restart must restore the updated, empty, and zero scores");
    require(loadAll(restarted, directory.path, diagnostics) && restarted.students.size() == 2 &&
            restarted.courses.size() == 2 && restarted.enrollments.size() == 3,
            "Repeated loading must not duplicate records");
}

} // namespace

int main() {
    try {
        testReports();
        testPersistence();
    } catch (const std::exception& error) {
        std::cerr << "test_b failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "test_b passed: reports and persistence\n";
    return 0;
}
