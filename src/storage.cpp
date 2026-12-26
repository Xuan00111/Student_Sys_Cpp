#include "storage.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <initializer_list>
#include <ostream>
#include <set>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace school {
namespace {

constexpr const char* studentsFile = "students.txt";
constexpr const char* coursesFile = "courses.txt";
constexpr const char* enrollmentsFile = "enrollments.txt";
constexpr const char* stagingName = ".student_sys-save";

using Ids = std::unordered_set<Text>;

struct CourseRow {
    Course course;
    std::size_t lineNumber;
};

struct SaveFile {
    const char* name;
    bool hadOriginal = false;
    bool backedUp = false;
    bool installed = false;
};

using SaveFiles = std::array<SaveFile, 3>;

void warnRow(std::ostream& diagnostics, const char* fileName, std::size_t lineNumber,
             const char* reason) {
    diagnostics << fileName << " 第 " << lineNumber << " 行：" << reason << " 已跳过。\n";
}

std::vector<Text> splitFields(const Text& line) {
    std::vector<Text> fields;
    std::size_t start = 0;
    for (auto comma = line.find(','); comma != Text::npos; comma = line.find(',', start)) {
        fields.push_back(line.substr(start, comma - start));
        start = comma + 1;
    }
    fields.push_back(line.substr(start));
    return fields;
}

template <typename ParseRow>
bool readRows(const std::filesystem::path& directory, const char* fileName,
              std::size_t fieldCount, std::ostream& diagnostics, ParseRow parseRow) {
    const auto path = directory / fileName;
    std::error_code error;
    const auto status = std::filesystem::status(path, error);
    if (status.type() == std::filesystem::file_type::not_found) {
        diagnostics << fileName << " 不存在，按空表处理。\n";
        return true;
    }
    if (error || !std::filesystem::is_regular_file(status)) {
        diagnostics << fileName << " 无法作为普通文件读取。\n";
        return false;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        diagnostics << fileName << " 无法打开。\n";
        return false;
    }

    Text line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const auto fields = splitFields(line);
        const char* reason = fields.size() == fieldCount ? parseRow(fields, lineNumber)
                                                        : "字段数不正确。";
        if (reason != nullptr) {
            warnRow(diagnostics, fileName, lineNumber, reason);
        }
    }

    if (input.bad() || !input.eof()) {
        diagnostics << fileName << " 读取中断。\n";
        return false;
    }
    return true;
}

bool allDigits(std::string_view text) {
    return std::all_of(text.begin(), text.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
}

bool validStudentId(const Text& id) {
    return id.size() >= 6 && id.size() <= 10 && allDigits(id);
}

bool validCourseId(std::string_view id) {
    return id.size() == 5 && id[0] >= 'A' && id[0] <= 'Z' && id[1] >= 'A' && id[1] <= 'Z'
           && allDigits(id.substr(2));
}

bool parseInteger(const Text& field, int minimum, int maximum, int& value) {
    const char* end = field.data() + field.size();
    const auto result = std::from_chars(field.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end && value >= minimum && value <= maximum;
}

void discardBrokenPrerequisites(const std::vector<CourseRow>& rows, Ids& courseIds,
                                std::ostream& diagnostics) {
    std::unordered_multimap<Text, std::size_t> dependents;
    std::vector<std::size_t> broken;
    for (std::size_t index = 0; index < rows.size(); ++index) {
        const auto& prerequisite = rows[index].course.prerequisite;
        if (prerequisite.empty()) {
            continue;
        }
        if (courseIds.count(prerequisite) == 0) {
            broken.push_back(index);
        } else {
            dependents.emplace(prerequisite, index);
        }
    }

    // Removing a course can invalidate courses that listed it as a prerequisite.
    for (std::size_t next = 0; next < broken.size(); ++next) {
        const auto& row = rows[broken[next]];
        courseIds.erase(row.course.id);
        warnRow(diagnostics, coursesFile, row.lineNumber, "先修课程不存在或无效。");
        const auto affected = dependents.equal_range(row.course.id);
        for (auto it = affected.first; it != affected.second; ++it) {
            broken.push_back(it->second);
        }
    }
}

bool writeFields(std::ostream& output, std::initializer_list<std::string_view> fields) {
    bool first = true;
    for (const auto field : fields) {
        if (field.find_first_of(",\r\n") != std::string_view::npos) {
            return false;
        }
        if (!first) {
            output.put(',');
        }
        output << field;
        first = false;
    }
    output.put('\n');
    return true;
}

template <typename Rows, typename WriteRow>
bool writeRows(const std::filesystem::path& staging, const char* fileName, const Rows& rows,
               std::ostream& diagnostics, WriteRow writeRow) {
    std::ofstream output(staging / fileName, std::ios::binary);
    if (!output) {
        diagnostics << fileName << " 无法创建临时文件。\n";
        return false;
    }

    std::size_t lineNumber = 0;
    for (const auto& row : rows) {
        ++lineNumber;
        if (!writeRow(output, row)) {
            diagnostics << fileName << " 第 " << lineNumber << " 行的字段含有逗号或换行，无法保存。\n";
            return false;
        }
    }

    output.close();
    if (!output) {
        diagnostics << fileName << " 写入或关闭临时文件失败。\n";
        return false;
    }
    return true;
}

std::filesystem::path backupPath(const std::filesystem::path& staging, const SaveFile& file) {
    return staging / (Text(file.name) + ".bak");
}

bool installFiles(const std::filesystem::path& directory, const std::filesystem::path& staging,
                  SaveFiles& files, std::ostream& diagnostics) {
    for (auto& file : files) {
        std::error_code error;
        const auto status = std::filesystem::symlink_status(directory / file.name, error);
        if (status.type() != std::filesystem::file_type::not_found) {
            if (error || !std::filesystem::is_regular_file(status)) {
                diagnostics << file.name << " 不是可替换的普通文件，无法保存。\n";
                return false;
            }
            file.hadOriginal = true;
        }
    }

    for (auto& file : files) {
        const auto destination = directory / file.name;
        std::error_code error;
        if (file.hadOriginal) {
            std::filesystem::rename(destination, backupPath(staging, file), error);
            if (error) {
                diagnostics << file.name << " 的原文件无法备份。\n";
                return false;
            }
            file.backedUp = true;
        }

        std::filesystem::rename(staging / file.name, destination, error);
        if (error) {
            diagnostics << file.name << " 的新文件无法替换到数据目录。\n";
            return false;
        }
        file.installed = true;
    }
    return true;
}

bool restoreFiles(const std::filesystem::path& directory, const std::filesystem::path& staging,
                  const SaveFiles& files, std::ostream& diagnostics) {
    bool restored = true;
    for (auto it = files.rbegin(); it != files.rend(); ++it) {
        const auto destination = directory / it->name;
        std::error_code error;
        if (it->installed) {
            std::filesystem::remove(destination, error);
        }
        if (!error && it->backedUp) {
            std::filesystem::rename(backupPath(staging, *it), destination, error);
        }
        if (error) {
            diagnostics << it->name << " 恢复失败，已保留 " << stagingName << " 中的备份。\n";
            restored = false;
        }
    }
    return restored;
}

void cleanStaging(const std::filesystem::path& staging, const SaveFiles& files,
                  std::ostream& diagnostics) {
    std::error_code error;
    for (const auto& file : files) {
        std::filesystem::remove(staging / file.name, error);
        std::filesystem::remove(backupPath(staging, file), error);
    }
    std::filesystem::remove(staging, error);
    if (error) {
        diagnostics << "无法清理临时保存目录 " << stagingName << "。\n";
    }
}

} // namespace

bool loadAll(Database& db, const std::filesystem::path& directory, std::ostream& diagnostics) {
    std::error_code error;
    if (std::filesystem::exists(directory / stagingName, error) || error) {
        diagnostics << "无法读取数据：临时保存目录 " << stagingName << " 存在或无法访问。\n";
        return false;
    }

    Database loaded;
    Ids studentIds;
    Ids courseIds;
    std::vector<CourseRow> courseRows;

    if (!readRows(directory, studentsFile, 3, diagnostics,
        [&](const std::vector<Text>& fields, std::size_t) -> const char* {
            const auto& id = fields[0];
            const auto& name = fields[1];
            const auto& type = fields[2];
            if (!validStudentId(id)) {
                return "学号必须是 6 到 10 位数字。";
            }
            if (name.empty()) {
                return "姓名不能为空。";
            }
            if (type != "本科" && type != "研究生" && type != "助教") {
                return "学生类型无效。";
            }
            if (!studentIds.insert(id).second) {
                return "学号重复。";
            }
            loaded.students.push_back({id, name, type});
            return nullptr;
        })) {
        return false;
    }

    if (!readRows(directory, coursesFile, 5, diagnostics,
        [&](const std::vector<Text>& fields, std::size_t lineNumber) -> const char* {
            const auto& id = fields[0];
            const auto& name = fields[1];
            const auto& prerequisite = fields[4];
            int credits = 0;
            int capacity = 0;
            if (!validCourseId(id)) {
                return "课程号必须由两位大写字母和三位数字组成。";
            }
            if (name.empty()) {
                return "课程名称不能为空。";
            }
            if (!parseInteger(fields[2], 1, 6, credits)) {
                return "学分必须是 1 到 6 的整数。";
            }
            if (!parseInteger(fields[3], 1, 200, capacity)) {
                return "容量必须是 1 到 200 的整数。";
            }
            if (!prerequisite.empty() && (!validCourseId(prerequisite) || prerequisite == id)) {
                return "先修课程号无效或指向本课程。";
            }
            if (!courseIds.insert(id).second) {
                return "课程号重复。";
            }
            courseRows.push_back({{id, name, credits, capacity, prerequisite}, lineNumber});
            return nullptr;
        })) {
        return false;
    }

    discardBrokenPrerequisites(courseRows, courseIds, diagnostics);
    for (auto& row : courseRows) {
        if (courseIds.count(row.course.id) != 0) {
            loaded.courses.push_back(std::move(row.course));
        }
    }

    std::set<std::pair<Text, Text>> enrollmentKeys;
    if (!readRows(directory, enrollmentsFile, 3, diagnostics,
        [&](const std::vector<Text>& fields, std::size_t) -> const char* {
            const auto& studentId = fields[0];
            const auto& courseId = fields[1];
            const auto& scoreField = fields[2];
            if (studentIds.count(studentId) == 0) {
                return "学号对应的学生不存在。";
            }
            if (courseIds.count(courseId) == 0) {
                return "课程号对应的课程不存在或无效。";
            }
            int score = 0;
            if (!scoreField.empty() && !parseInteger(scoreField, 0, 100, score)) {
                return "成绩必须为空或 0 到 100 的整数。";
            }
            if (!enrollmentKeys.emplace(studentId, courseId).second) {
                return "选课记录重复。";
            }
            loaded.enrollments.push_back({studentId, courseId,
                scoreField.empty() ? std::nullopt : std::optional<int>{score}});
            return nullptr;
        })) {
        return false;
    }

    db = std::move(loaded);
    return true;
}

bool saveAll(const Database& db, const std::filesystem::path& directory, std::ostream& diagnostics) {
    const auto staging = directory / stagingName;
    std::error_code error;
    if (!std::filesystem::create_directory(staging, error)) {
        diagnostics << "无法创建临时保存目录 " << stagingName << "，目录可能已存在或不可写。\n";
        return false;
    }

    SaveFiles files{{{studentsFile}, {coursesFile}, {enrollmentsFile}}};
    if (!writeRows(staging, studentsFile, db.students, diagnostics,
        [](std::ostream& output, const Student& student) {
            return writeFields(output, {student.id, student.name, student.type});
        }) || !writeRows(staging, coursesFile, db.courses, diagnostics,
        [](std::ostream& output, const Course& course) {
            return writeFields(output, {course.id, course.name, std::to_string(course.credits),
                                        std::to_string(course.capacity), course.prerequisite});
        }) || !writeRows(staging, enrollmentsFile, db.enrollments, diagnostics,
        [](std::ostream& output, const Enrollment& enrollment) {
            const Text score = enrollment.score.has_value() ? std::to_string(*enrollment.score) : Text{};
            return writeFields(output, {enrollment.studentId, enrollment.courseId, score});
        })) {
        cleanStaging(staging, files, diagnostics);
        return false;
    }

    const bool saved = installFiles(directory, staging, files, diagnostics);
    if (saved || restoreFiles(directory, staging, files, diagnostics)) {
        cleanStaging(staging, files, diagnostics);
    }
    return saved;
}

} // namespace school
