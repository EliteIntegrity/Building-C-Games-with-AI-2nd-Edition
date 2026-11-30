# The tests: a console program of doctest tests, the contracts among them; a
# second, of the book's own Chapter 6 and 7 tests; and the include check.
# CTest runs all three.

# doctest is one header, which the tests include as "doctest/doctest.h".
# SYSTEM keeps the warnings in other people's code out of ours.
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE
    "${PROJECT_SOURCE_DIR}/third_party")

add_executable(tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/Chapter05Tests.cpp
    contracts/Chapter06Tests.cpp
    contracts/Chapter06TurnTests.cpp
    contracts/Chapter07Tests.cpp
    contracts/Chapter07EffectTests.cpp
    contracts/Chapter07EnemyTests.cpp
    contracts/Chapter07LampTests.cpp
    contracts/Chapter07RecordTests.cpp)
target_link_libraries(tests PRIVATE rules doctest)
add_test(NAME tests COMMAND tests)

# The golden records, which the tests read from the source folder, so every
# build replays the same ones
target_compile_definitions(tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/records")

# The book's own Chapter 6 and 7 tests, from its repository, as a second
# check on the game. Our contract was written apart from the book's, so the
# copies in book/ are changed only where the two name things differently or
# chose different conventions. They use the helpers in contracts/, and book/
# has the ones of the book's they lack.
add_executable(book_tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    book/TestHelpers.h
    book/TestHelpers.cpp
    book/Chapter06Tests.cpp
    book/Chapter07Tests.cpp)
target_link_libraries(book_tests PRIVATE rules doctest)
add_test(NAME book_tests COMMAND book_tests)

# The book's golden record, which its Chapter 7 test makes the first time it
# runs, and replays every time after. It's kept in book/records, apart from
# ours
target_compile_definitions(book_tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/book/records")

# Checks every #include in src/ and tests/ against the table in AGENTS.md.
add_test(NAME includes
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludes.cmake")
