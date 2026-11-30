# The test file check. A test file that no test program is built from never
# runs, and nothing says so, so this fails on any C++ file in tests/ that
# isn't in its program: tests.exe; or for the book's own tests in
# tests/book, book_tests.exe; or from Chapter 15, for the real canvas's
# harness in tests/canvas, canvas_tests.exe, as AGENTS.md says. CTest runs
# it as
#
#     cmake -DROOT=<the project folder> -DBUILT=<test_files.cmake>
#         -P tests/CheckTestFiles.cmake
#
# test_files.cmake is the file tests/CMakeLists.txt writes in the build
# folder, which says what each program is built from, as the build knows
# it: it sets BUILT_FROM to the folder its files are named from, and
# BUILT_tests, BUILT_book_tests and BUILT_canvas_tests to their lists. A
# header counts as in a program when it's listed there, as every one is, so
# Visual Studio shows it with the program's files.
cmake_minimum_required(VERSION 3.25)

foreach(needed ROOT BUILT)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "Say which folder to check, and where the list "
            "of what the test programs are built from is: cmake "
            "-DROOT=<the project folder> -DBUILT=<test_files.cmake> "
            "-P ${CMAKE_SCRIPT_MODE_FILE}")
    endif()
endforeach()
include("${BUILT}")

# The test programs, and the files in each, as paths from ROOT
set(PROGRAMS tests book_tests canvas_tests)
foreach(program IN LISTS PROGRAMS)
    set(in_${program} "")
    foreach(source IN LISTS BUILT_${program})
        get_filename_component(path "${source}" ABSOLUTE
            BASE_DIR "${BUILT_FROM}")
        file(RELATIVE_PATH path "${ROOT}" "${path}")
        list(APPEND in_${program} "${path}")
    endforeach()
endforeach()

file(GLOB_RECURSE files RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/tests/*")
list(FILTER files INCLUDE REGEX "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")
list(SORT files)

set(problems "")
set(fileCount 0)
foreach(file IN LISTS files)
    math(EXPR fileCount "${fileCount} + 1")
    if(file MATCHES "^tests/book/")
        set(program book_tests)
    elseif(file MATCHES "^tests/canvas/")
        set(program canvas_tests)
    else()
        set(program tests)
    endif()
    if(file IN_LIST in_${program})
        continue()
    endif()
    if(file MATCHES "\\.(h|hpp|inl|ipp)$")
        string(CONCAT problem "${file} isn't listed with ${program}.exe's "
            "files: add it to them in tests/CMakeLists.txt, as every "
            "header is")
    else()
        string(CONCAT problem "${file} isn't built into ${program}.exe, so "
            "it never runs: add it to ${program}'s files in "
            "tests/CMakeLists.txt, or in its own folder's CMakeLists.txt, "
            "as tests/screen's folders have")
    endif()
    list(APPEND problems "${problem}")
endforeach()

if(fileCount EQUAL 0)
    list(APPEND problems "${ROOT}/tests has no C++ files")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The test file check found ${problemCount} "
        "problem(s):\n  ${report}")
endif()
message(STATUS "The test file check passed: all ${fileCount} C++ files in "
    "tests/ are in their programs, tests.exe or, for those in tests/book, "
    "book_tests.exe, and for those in tests/canvas, canvas_tests.exe")
