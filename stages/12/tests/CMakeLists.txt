# The tests: a console program of doctest tests, the contracts among them; a
# second, of the book's own Chapter 6, 7, 8, 11 and 12 tests; the include
# check; and the runner check. CTest runs all four.

# doctest is one header, which the tests include as "doctest/doctest.h".
# SYSTEM keeps the warnings in other people's code out of ours.
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE
    "${PROJECT_SOURCE_DIR}/third_party")

# The contracts, in contracts/, are the owner's. Our own tests, of what the
# contracts don't reach, are in engine/
add_executable(tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/EventCheck.cpp
    contracts/DataHelpers.h
    contracts/DataHelpers.cpp
    contracts/Chapter11Helpers.h
    contracts/Chapter11Helpers.cpp
    contracts/Chapter11Catalog.cpp
    contracts/Chapter12Helpers.h
    contracts/Chapter12Helpers.cpp
    contracts/Chapter12Catalog.cpp
    contracts/Chapter05Tests.cpp
    contracts/Chapter06Tests.cpp
    contracts/Chapter06TurnTests.cpp
    contracts/Chapter07Tests.cpp
    contracts/Chapter07EffectTests.cpp
    contracts/Chapter07EnemyTests.cpp
    contracts/Chapter07LampTests.cpp
    contracts/Chapter07RecordTests.cpp
    contracts/Chapter08Tests.cpp
    contracts/Chapter08FileTests.cpp
    contracts/Chapter08CardTests.cpp
    contracts/Chapter08EffectTests.cpp
    contracts/Chapter08EnemyTests.cpp
    contracts/Chapter08FingerprintTests.cpp
    contracts/Chapter11StatusTests.cpp
    contracts/Chapter11DamageTests.cpp
    contracts/Chapter11EffectTests.cpp
    contracts/Chapter11CardTests.cpp
    contracts/Chapter11MomentTests.cpp
    contracts/Chapter11FindTests.cpp
    contracts/Chapter11FindFileTests.cpp
    contracts/Chapter11CardFieldTests.cpp
    contracts/Chapter11EffectFieldTests.cpp
    contracts/Chapter11FingerprintTests.cpp
    contracts/Chapter12RngTests.cpp
    contracts/Chapter12PlanTests.cpp
    contracts/Chapter12ChanceTests.cpp
    contracts/Chapter12RuleTests.cpp
    contracts/Chapter12CallTests.cpp
    contracts/Chapter12EnemyTests.cpp
    contracts/Chapter12FileTests.cpp
    contracts/Chapter12EffectFieldTests.cpp
    contracts/Chapter12FingerprintTests.cpp
    engine/StarterFightTests.cpp
    engine/SavedFightTests.cpp
    engine/DesignCardTests.cpp
    engine/EnemyNameTests.cpp
    engine/ProblemTextTests.cpp)
target_link_libraries(tests PRIVATE rules content doctest)
add_test(NAME tests COMMAND tests)

# The golden records, and the real data files, which the tests read from the
# source folder, so every build replays the same records with the same data
target_compile_definitions(tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/records"
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")

# The book's own Chapter 6, 7, 8, 11 and 12 tests, from its repository, as a
# second check on the game. Our contract was written apart from the book's, so
# the copies in book/ are changed only where the two name things differently
# or chose different conventions. They use the helpers in contracts/, and
# book/ has the ones of the book's they lack.
add_executable(book_tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/EventCheck.cpp
    contracts/DataHelpers.h
    contracts/DataHelpers.cpp
    book/TestHelpers.h
    book/TestHelpers.cpp
    book/Chapter06Tests.cpp
    book/Chapter07Tests.cpp
    book/Chapter08Tests.cpp
    book/Chapter11Tests.cpp
    book/Chapter11DataTests.cpp
    book/Chapter12Tests.cpp
    book/Chapter12DataTests.cpp)
target_link_libraries(book_tests PRIVATE rules content doctest)
add_test(NAME book_tests COMMAND book_tests)

# The book's golden record, which its Chapter 7 test makes the first time it
# runs, and replays every time after. It's kept in book/records, apart from
# ours. Its starting catalog and deck come from the real data files, as ours
# do
target_compile_definitions(book_tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/book/records"
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")

# Checks every #include in src/ and tests/ against the table in AGENTS.md.
add_test(NAME includes
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludes.cmake")

# Replays records with the runner, and checks the code it exits with and
# what it prints. It writes its own record in the build folder
add_test(NAME runner
    COMMAND "${CMAKE_COMMAND}" "-DRUNNER=$<TARGET_FILE:runner>"
        "-DRECORDS=${CMAKE_CURRENT_SOURCE_DIR}/records"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/runner_check"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckRunner.cmake")
