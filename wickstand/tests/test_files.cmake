# The check that every test file is built into the test program. A test
# file is a file of C++ in the tests folder, or in a folder under it, that
# holds a doctest test case, such as TEST_CASE("..."). The check asks the
# test program for its list of test cases, which names the file each one
# is in, and fails for every test file with none in that list. The folders
# of the checks' planted faults, which are never built, are left out. It
# also fails when it finds no test file, or the program lists no test
# case, since a check that passes on nothing is telling a lie.
#
# CTest runs it as
#
#     cmake -D TESTS=<folder> -D PROGRAM=<program> -P tests/test_files.cmake
#
# Given -D LISTING=<file> in place of the program, it reads the list from
# that file, as the program writes it. Given -D EXPECT=<file> as well, it
# passes only if the faults it finds are exactly the lines of that file.
# That's how it shows it finds them. Each path may be named in full or from
# wherever the check is run.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED TESTS)
    message(FATAL_ERROR "Name the folder of tests, with -D TESTS=<folder>")
endif()
if(NOT DEFINED PROGRAM AND NOT DEFINED LISTING)
    message(FATAL_ERROR "Name the test program, with -D PROGRAM=<program>")
endif()

# The folders of planted faults under the tests folder, never built
set(left_out borders sizes test_files contract)

# A line that begins a doctest test case: TEST_CASE, SCENARIO, and the
# others of their kind, such as TEST_CASE_FIXTURE
set(test_case "^[ \t]*(DOCTEST_)?(TEST_CASE|SCENARIO)[A-Z_]*[ \t]*\\(")

# Each path named in full, with forward slashes. A path that isn't full is
# taken from wherever the check is run
foreach(path IN ITEMS TESTS PROGRAM LISTING EXPECT)
    if(DEFINED ${path})
        cmake_path(SET ${path} NORMALIZE "${${path}}")
        cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
    endif()
endforeach()
string(REGEX REPLACE "([^:/])/+$" "\\1" TESTS "${TESTS}")

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# The test program's list of its test cases, as XML, the skipped ones
# too, such as those that apply only where one program can start another
if(DEFINED LISTING)
    file(READ "${LISTING}" listing)
else()
    execute_process(COMMAND "${PROGRAM}" --list-test-cases --no-skip
        --reporters=xml
        OUTPUT_VARIABLE listing ERROR_VARIABLE errors
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "The test program couldn't list its test "
            "cases. It ended with ${result}, saying:\n${errors}")
    endif()
endif()

# The files the listed test cases are in, as the program names them, with
# forward slashes and in lowercase, since Windows doesn't mind the case.
# Only a test case has a filename, and its quotes are always written as
# &quot;, though a > in its name may be written as it is
string(REPLACE "\\" "/" listing "${listing}")
string(REPLACE ";" "," listing "${listing}")
string(REGEX MATCHALL "filename=\"[^\"]*\"" cases "${listing}")
set(named "")
foreach(case IN LISTS cases)
    string(REGEX REPLACE "^filename=\"(.*)\"$" "\\1" name "${case}")
    string(REPLACE "&lt;" "<" name "${name}")
    string(REPLACE "&gt;" ">" name "${name}")
    string(REPLACE "&quot;" "\"" name "${name}")
    string(REPLACE "&apos;" "'" name "${name}")
    string(REPLACE "&amp;" "&" name "${name}")
    string(TOLOWER "${name}" name)
    list(APPEND named "${name}")
endforeach()
list(REMOVE_DUPLICATES named)
if(NOT named)
    message(FATAL_ERROR "The test program lists no test case, so there's "
        "nothing to check the test files against.")
endif()

# Every file of C++ under the tests folder, but for the planted faults
get_filename_component(folder "${TESTS}" NAME)
file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${TESTS}"
    "${TESTS}/*")
list(FILTER files INCLUDE REGEX "\\.(h|hh|hpp|hxx|inl|c|cc|cpp|cxx)$")
foreach(planted IN LISTS left_out)
    list(FILTER files EXCLUDE REGEX "^${planted}/")
endforeach()
list(SORT files)

set(faults "")
set(count 0)
foreach(file IN LISTS files)
    file(STRINGS "${TESTS}/${file}" begun REGEX "${test_case}"
        ENCODING UTF-8)
    if(NOT begun)
        continue()
    endif()
    math(EXPR count "${count} + 1")

    # It's built if a listed test case is in a file whose path ends with
    # the tests folder's name and the file's place in it
    string(TOLOWER "/${folder}/${file}" tail)
    string(LENGTH "${tail}" tail_size)
    set(built FALSE)
    foreach(name IN LISTS named)
        string(LENGTH "${name}" name_size)
        if(name_size LESS tail_size)
            continue()
        endif()
        math(EXPR start "${name_size} - ${tail_size}")
        string(SUBSTRING "${name}" ${start} -1 end)
        if(end STREQUAL tail)
            set(built TRUE)
            break()
        endif()
    endforeach()
    if(NOT built)
        fault("${folder}/${file}: holds test cases, but none of them is in "
            "the test program")
    endif()
endforeach()

# A check that finds no test file would pass on nothing, so it fails
if(count EQUAL 0)
    message(FATAL_ERROR "There's nothing to check: ${TESTS} holds no file "
        "with a test case in it. Name the folder of tests, with "
        "-D TESTS=<folder>.")
endif()

if(DEFINED EXPECT)
    file(STRINGS "${EXPECT}" expected)
    list(TRANSFORM expected REPLACE "\r$" "")
    list(SORT faults)
    list(SORT expected)
    if(NOT faults STREQUAL expected)
        list(JOIN faults "\n  " found)
        list(JOIN expected "\n  " wanted)
        message(FATAL_ERROR "The check found:\n  ${found}\n"
            "but it should have found:\n  ${wanted}")
    endif()
    list(LENGTH expected expected_count)
    message(STATUS "The check found all ${expected_count} faults it should, "
        "and no others, in ${count} test files")
elseif(faults)
    list(LENGTH faults fault_count)
    list(JOIN faults "\n  " found)
    set(noun "test files aren't")
    if(fault_count EQUAL 1)
        set(noun "test file isn't")
    endif()
    message(FATAL_ERROR "${fault_count} ${noun} built into the test "
        "program:\n  ${found}\n"
        "CMakeLists.txt builds the test program from every .cpp file "
        "directly in tests, so a file of tests belongs there.")
else()
    message(STATUS "All ${count} test files are built into the test "
        "program")
endif()
