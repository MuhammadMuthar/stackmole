// test_helpers.h - what every test program needs: the CHECK macro and a temp folder.
//
// Each test_*.cpp file is its own small program.  Build them all with
//     ./build.sh          (or build.bat on Windows)
// and run them from the project folder, e.g.  ./test_parser
#pragma once
#include <filesystem>
#include <iostream>
#include <string>

inline int failures = 0, checks = 0;

// CHECK(something that must be true)
#define CHECK(condition)                                                                    \
    do {                                                                                    \
        checks++;                                                                           \
        if (!(condition)) {                                                                 \
            failures++;                                                                     \
            std::cout << "  FAILED line " << __LINE__ << ": " #condition << "\n";          \
        }                                                                                   \
    } while (0)

// 8 questions, their answers and one tag-wiki row, in the real Posts.xml format.
const std::string FIXTURE = "tests/fixtures/mini_posts.xml";

// An empty folder in the system's temp directory.
inline std::string temp_dir(const std::string& name) {
    std::string dir = (std::filesystem::temp_directory_path() / ("stackmole_test_" + name)).string();
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    return dir;
}

// Print the summary; the exit code is 0 only if every check passed.
inline int finish_tests(const char* name) {
    std::cout << name << ": " << checks - failures << " of " << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
