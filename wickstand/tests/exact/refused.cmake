# Builds one of the trials of the guards against fast math, and passes only
# if the build fails, and fails by a guard's own words, "fractions must be
# exact", so that a build failing for any other reason, or a guard that
# lets the setting through, fails the trial. CTest runs it, as each
# exact-finds-... check, as
#
#     cmake -D BUILD=<folder> -D TARGET=<trial> -P tests/exact/refused.cmake
#
# Given -D EMCC_CFLAGS=<settings> as well, it builds with EMCC_CFLAGS set
# to them, as Emscripten reads it while the build runs.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED BUILD OR NOT DEFINED TARGET)
    message(FATAL_ERROR "Name the build's folder and the trial, with "
        "-D BUILD=<folder> -D TARGET=<trial>")
endif()
if(DEFINED EMCC_CFLAGS)
    set(ENV{EMCC_CFLAGS} "${EMCC_CFLAGS}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${BUILD}"
        --target "${TARGET}"
    OUTPUT_VARIABLE printed ERROR_VARIABLE printed
    RESULT_VARIABLE result)
if(result EQUAL 0)
    message(FATAL_ERROR "${TARGET} built, but a guard should have refused "
        "it:\n${printed}")
elseif(NOT printed MATCHES "fractions must be exact")
    message(FATAL_ERROR "${TARGET} failed to build, but not by a guard's "
        "words, \"fractions must be exact\":\n${printed}")
endif()
message(STATUS "${TARGET} was refused, by a guard's words")
