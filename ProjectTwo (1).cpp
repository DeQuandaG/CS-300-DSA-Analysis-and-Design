#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using std::cin;
using std::cout;
using std::endl;
using std::getline;
using std::ifstream;
using std::ostringstream;
using std::pair;
using std::string;
using std::unordered_map;
using std::vector;

struct Course {
    string courseCode;         // Canonical code like CS101 or MATH113
    string title;              // Full course title
    vector<string> prereqCodes; // List of prerequisite course codes
};

static string trim(const string& value) {
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(start, end - start);
}

static string toUpper(const string& value) {
    string result = value;
    for (char& c : result) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return result;
}

static string canonicalCourseCode(const string& rawCode) {
    string trimmed = trim(rawCode);
    string result;
    result.reserve(trimmed.size());
    for (char ch : trimmed) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            result.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
        }
    }
    return result;
}

static vector<string> splitTokens(const string& text, char delimiter) {
    vector<string> tokens;
    std::stringstream ss(text);
    string token;
    while (std::getline(ss, token, delimiter)) {
        string trimmed = trim(token);
        if (!trimmed.empty()) {
            tokens.push_back(trimmed);
        }
    }
    return tokens;
}

static bool parseCourseLine(const string& line, Course& course) {
    if (line.empty()) {
        return false;
    }

    vector<string> fields;
    std::stringstream ss(line);
    string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(trim(field));
    }

    if (fields.size() < 2) {
        return false;
    }

    string codeField = fields[0];
    string titleField;
    string prereqField;

    if (fields.size() == 2) {
        titleField = fields[1];
    } else {
        // Treat everything between code and last field as title if the title contains commas.
        titleField = fields[1];
        for (size_t i = 2; i + 1 < fields.size(); ++i) {
            titleField += ", ";
            titleField += fields[i];
        }
        prereqField = fields.back();
    }

    course.courseCode = canonicalCourseCode(codeField);
    course.title = titleField;

    if (!prereqField.empty()) {
        if (toUpper(prereqField) != "NONE") {
            vector<string> prereqs = splitTokens(prereqField, ';');
            for (const string& prereq : prereqs) {
                course.prereqCodes.push_back(canonicalCourseCode(prereq));
            }
        }
    }
    return true;
}

static pair<string, int> splitAlphaNumeric(const string& code) {
    string letters;
    string digits;
    size_t index = 0;
    while (index < code.size() && std::isalpha(static_cast<unsigned char>(code[index]))) {
        letters.push_back(code[index]);
        ++index;
    }
    while (index < code.size() && std::isdigit(static_cast<unsigned char>(code[index]))) {
        digits.push_back(code[index]);
        ++index;
    }
    int number = 0;
    if (!digits.empty()) {
        number = std::stoi(digits);
    }
    return {letters, number};
}

static bool courseCodeCompare(const Course& a, const Course& b) {
    auto left = splitAlphaNumeric(a.courseCode);
    auto right = splitAlphaNumeric(b.courseCode);
    if (left.first != right.first) {
        return left.first < right.first;
    }
    if (left.second != right.second) {
        return left.second < right.second;
    }
    return a.courseCode < b.courseCode;
}

static bool loadCourseData(const string& filename,
                           vector<Course>& courses,
                           unordered_map<string, int>& lookup) {
    ifstream input(filename);
    if (!input.is_open()) {
        cout << "Error: Unable to open file '" << filename << "'. Please check the file name and try again." << endl;
        return false;
    }

    courses.clear();
    lookup.clear();
    string line;
    int lineNumber = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        string trimmedLine = trim(line);
        if (trimmedLine.empty() || trimmedLine.rfind("#", 0) == 0) {
            continue;
        }

        Course course;
        if (!parseCourseLine(trimmedLine, course)) {
            cout << "Warning: Skipping invalid line " << lineNumber << "." << endl;
            continue;
        }

        if (course.courseCode.empty()) {
            cout << "Warning: Skipping line " << lineNumber << " with missing course code." << endl;
            continue;
        }
        if (lookup.find(course.courseCode) != lookup.end()) {
            cout << "Warning: Duplicate course code '" << course.courseCode << "' on line " << lineNumber << ". Skipping." << endl;
            continue;
        }

        lookup[course.courseCode] = static_cast<int>(courses.size());
        courses.push_back(course);
    }

    if (courses.empty()) {
        cout << "Warning: No course data was loaded from the file." << endl;
        return false;
    }
    return true;
}

static void printCourseList(const vector<Course>& courses) {
    vector<Course> filtered;
    filtered.reserve(courses.size());
    for (const Course& course : courses) {
        if (course.courseCode.rfind("CS", 0) == 0 || course.courseCode.rfind("MATH", 0) == 0 || course.courseCode.rfind("MAT", 0) == 0) {
            filtered.push_back(course);
        }
    }

    if (filtered.empty()) {
        cout << "No Computer Science or Math courses are currently loaded." << endl;
        return;
    }

    std::sort(filtered.begin(), filtered.end(), courseCodeCompare);

    cout << "\nCourse List (Computer Science and Math)" << endl;
    cout << "--------------------------------------" << endl;
    for (const Course& course : filtered) {
        cout << course.courseCode << " - " << course.title << endl;
    }
}

static void printCourseDetails(const vector<Course>& courses,
                               const unordered_map<string, int>& lookup) {
    cout << "Enter the course number to look up (example: CS101): ";
    string inputCode;
    getline(cin, inputCode);
    string courseCode = canonicalCourseCode(inputCode);
    if (courseCode.empty()) {
        cout << "Error: No course code entered." << endl;
        return;
    }

    auto it = lookup.find(courseCode);
    if (it == lookup.end()) {
        cout << "Course '" << courseCode << "' was not found in the loaded data." << endl;
        return;
    }

    const Course& course = courses[it->second];
    cout << "\nCourse: " << course.courseCode << " - " << course.title << endl;
    cout << "Prerequisites:";
    if (course.prereqCodes.empty()) {
        cout << " None" << endl;
        return;
    }
    cout << "\n";
    for (const string& prereqCode : course.prereqCodes) {
        cout << "  " << prereqCode;
        auto prereqIt = lookup.find(prereqCode);
        if (prereqIt != lookup.end()) {
            const Course& prereqCourse = courses[prereqIt->second];
            cout << " - " << prereqCourse.title;
        } else {
            cout << " - " << "Title not found in loaded data";
        }
        cout << "\n";
    }
}

static void displayMenu() {
    cout << "\nAdvising Assistance Program Menu" << endl;
    cout << "1. Load the file data into the data structure" << endl;
    cout << "2. Print all Computer Science and Math courses in alphanumeric order" << endl;
    cout << "3. Print the course title and prerequisites for an individual course" << endl;
    cout << "9. Exit the program" << endl;
    cout << "Choose an option: ";
}

int main() {
    vector<Course> courses;
    unordered_map<string, int> courseLookup;
    bool dataLoaded = false;
    bool keepRunning = true;

    while (keepRunning) {
        displayMenu();
        string choice;
        getline(cin, choice);
        if (choice.empty()) {
            cout << "Error: Please enter a menu option." << endl;
            continue;
        }

        if (choice == "1") {
            cout << "Enter the name of the course data file: ";
            string filename;
            getline(cin, filename);
            filename = trim(filename);
            if (filename.empty()) {
                cout << "Error: File name cannot be empty." << endl;
                continue;
            }
            dataLoaded = loadCourseData(filename, courses, courseLookup);
            if (dataLoaded) {
                cout << "Data loaded successfully from '" << filename << "'." << endl;
            }
        } else if (choice == "2") {
            if (!dataLoaded) {
                cout << "Error: Load the course data first (option 1) before printing the course list." << endl;
            } else {
                printCourseList(courses);
            }
        } else if (choice == "3") {
            if (!dataLoaded) {
                cout << "Error: Load the course data first (option 1) before looking up course information." << endl;
            } else {
                printCourseDetails(courses, courseLookup);
            }
        } else if (choice == "9") {
            cout << "Exiting the Advising Assistance Program. Goodbye." << endl;
            keepRunning = false;
        } else {
            cout << "Error: Invalid option '" << choice << "'. Please select 1, 2, 3, or 9." << endl;
        }
    }

    return 0;
}
