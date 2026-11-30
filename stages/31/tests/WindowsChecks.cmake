# From Part 6's review, the checks that run on Windows alone, which
# tests/CMakeLists.txt includes, as it grew too long, as WebChecks.cmake
# holds the web's. The browser's build has none of them.
if(EMSCRIPTEN)
    return()
endif()

# From Part 5's review, the long job's own tests, in LongJobTests.ps1, which
# play a few of tools/longjob.ps1's batches with this build's runner, in a
# folder of their own in the build folder, and plant what the job must
# catch, as docs/LONGJOB.md says. Only on Windows, since the job copies and
# plays runner.exe, where the browser's build has a runner for Node
add_test(NAME longjob
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_SOURCE_DIR}/LongJobTests.ps1"
        -Runner "$<TARGET_FILE:runner>"
        -Work "${CMAKE_CURRENT_BINARY_DIR}/longjob_check")

# From Part 6's review, the crash check of a real game, CheckCrash.cmake,
# as docs/SHIP.md says: copies of the game, each crashed in a child process
# as the crash check asks, a real fault among them, leaving their logs. In
# windows-debug alone: the release's game reads its files from beside it,
# so the release's own check crashes it, in tools/release.ps1, and
# AddressSanitizer takes a fault for its own report, as it should
if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT WICKDOWN_ASAN)
    add_test(NAME crash
        COMMAND "${CMAKE_COMMAND}" "-DGAME=$<TARGET_FILE:Wickdown>"
            "-DRUNNER=$<TARGET_FILE:runner>"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/crash_check"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckCrash.cmake")
endif()

# From Part 6's review, the release's notices, held to their inventory, in
# tools/release-notices-tests.ps1, as docs/SHIP.md says, which reads only
# this computer's own copies, and skips, with 77, where there's no
# Emscripten, whose ports hold the web's
add_test(NAME release_notices
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${PROJECT_SOURCE_DIR}/tools/release-notices-tests.ps1"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(release_notices PROPERTIES SKIP_RETURN_CODE 77)
