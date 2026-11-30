# The tests: one console program of doctest tests, the contracts among them,
# and the include check. CTest runs them both.

# doctest is one header, which the tests include as "doctest/doctest.h".
# SYSTEM keeps the warnings in other people's code out of ours.
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE
    "${PROJECT_SOURCE_DIR}/third_party")

add_executable(tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/Chapter05Tests.cpp)
target_link_libraries(tests PRIVATE rules doctest)
add_test(NAME tests COMMAND tests)

# Checks every #include in src/ and tests/ against the table in AGENTS.md.
add_test(NAME includes
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludes.cmake")
