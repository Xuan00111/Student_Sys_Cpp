#ifndef SCHOOL_MODELS_H
#define SCHOOL_MODELS_H

#include <optional>
#include <string>
#include <vector>

namespace school {

using Text = std::string;

struct Student {
    Text id;
    Text name;
    Text type;
};

struct Course {
    Text id;
    Text name;
    int credits;
    int capacity;
    Text prerequisite;
};

struct Enrollment {
    Text studentId;
    Text courseId;
    std::optional<int> score;
};

struct Database {
    std::vector<Student> students;
    std::vector<Course> courses;
    std::vector<Enrollment> enrollments;
};

enum class Status { Ok, Rejected, NeedConfirm };

struct Result {
    Status status;
    Text message;
};

struct StudentView {
    Student student;
    std::vector<Course> courses;
};

struct CourseView {
    Course course;
    int enrolled;
};

} // namespace school

#endif // SCHOOL_MODELS_H
