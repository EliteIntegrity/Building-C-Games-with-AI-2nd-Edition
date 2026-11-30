// The helpers for Chapter 25's tests of the same game on Windows and in
// Node, as docs/SAME.md says: small trees and files for the checks to read,
// and a check run as CTest runs it, with what it said.
#pragma once
#include <string>        // std::string, for paths, texts and what was said
#include <vector>        // std::vector, for a check's settings

// The helpers for Chapter 25's tests. The checks are CMake scripts in
// tests/, which SAME_ORDER_CHECK, NO_DECODER_CHECK and RUNNER_CHECK name,
// run by the CMake that CMAKE_PROGRAM names, on trees and files made in
// SAME_WORK_DIR, in the build folder. The runner check is given the runner
// this build made, which RUNNER_PROGRAM names: runner.exe on Windows, and in
// the web's build the launcher that runs it in Node

// What a check did: the code it exited with, and everything it said, on its
// output and its errors together
struct Checked
{
    int code = -1;
    std::string said;
};

// The folder for one case's tree or files, by this name, in the build
// folder, made empty, as a path with forward slashes
std::string freshFolder(const std::string& name);

// Writes this text, byte for byte, as the file at this path inside the
// folder, making the folders it's in
void writeFile(const std::string& folder, const std::string& file,
               const std::string& text);

// Runs the CMake script at this path with these settings, each as
// "NAME=value", as CTest runs a check, and says what it did. What it says
// goes in a file beside the folder it's given, never in it
Checked runCheck(const std::string& script,
                 const std::vector<std::string>& settings,
                 const std::string& saidFile);

// Whether the check passed: it exited with 0, saying these words
bool passedSaying(const Checked& checked, const std::string& words);

// Whether the check failed: it exited with anything but 0, and didn't say
// that it passed
bool failed(const Checked& checked);

// Whether the check said these words, on a line of their own, with nothing
// else on it but spaces, and perhaps more words after them
bool saidLine(const Checked& checked, const std::string& words);

// The same-order check, tests/CheckSameOrder.cmake, run on this tree, as
// CTest runs it on the project folder
Checked checkOrder(const std::string& tree);

// The no-decoder check, tests/CheckNoDecoder.cmake, run on this file, as
// CTest runs it on the page's .wasm
Checked checkDecoders(const std::string& wasm);

// Copies the golden records in tests/records, and the old ones in its old/,
// into this folder, but any run saved in a browser, whose name starts with
// browser-, so a case adds the ones it wants
void copyRecords(const std::string& folder);

// The text of the file of this name in tests/records, such as "run-22.txt"
std::string recordText(const std::string& name);

// The runner check, tests/CheckRunner.cmake, run with this build's runner on
// this records folder, with a folder of its own beside it for its own
// records, as CTest runs it on tests/records
Checked checkRecords(const std::string& records);
