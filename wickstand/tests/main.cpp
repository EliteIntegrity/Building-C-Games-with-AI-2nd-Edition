// The test program's entry point, which runs doctest's tests, or, given
// --fault-child, plays the part of the game in a child process that
// faults, for app_fault_tests.cpp. The tests for each part are in a file
// of their own beside this one.
#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include <cstring>

// Plays the game in a child process until it faults as a kind of fault
// names, with its save in a folder, for app_fault_tests.cpp, and returns
// the code to end with if it didn't.
int wickstandFaultChild(const char* kind, const char* folder);

// Runs the tests, or the child process that faults.
int main(int argc, char** argv) {
    if (argc == 4 && std::strcmp(argv[1], "--fault-child") == 0) {
        return wickstandFaultChild(argv[2], argv[3]);
    }
    return doctest::Context(argc, argv).run();
}
