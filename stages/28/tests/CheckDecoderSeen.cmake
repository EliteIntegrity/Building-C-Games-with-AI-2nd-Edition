# The no-decoder check's own control, from Part 4's review. The no-decoder
# check, CheckNoDecoder.cmake, knows SDL's readers of a picture's file only
# by the words each says, as SDL 3.4.2 says them, so a newer SDL that said
# them otherwise would pass a page with a reader in it. This runs it on a
# program built for Node that's known to hold both readers, since it's
# given Windows' side of the assets, which reads a PNG with SDL, and passes
# only if the check found both there, so a change of SDL's words fails it,
# where the no-decoder check itself would pass. CTest runs it in the web
# preset, on the tests' .wasm, as no_decoder_seen:
#
#     cmake -DCHECK=<CheckNoDecoder.cmake> -DWASM=<a .wasm with both readers>
#         -P tests/CheckDecoderSeen.cmake
cmake_minimum_required(VERSION 3.25)

foreach(needed CHECK WASM)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "CheckDecoderSeen.cmake needs -D${needed}, as "
            "its first comment says")
    endif()
endforeach()

execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DWASM=${WASM}" -P "${CHECK}"
    RESULT_VARIABLE code
    OUTPUT_VARIABLE said
    ERROR_VARIABLE said)

set(problems "")
if(code EQUAL 0)
    list(APPEND problems "the no-decoder check passed ${WASM}")
endif()
foreach(kind PNG BMP)
    string(FIND "${said}" "${WASM} holds SDL's reader of ${kind}" at)
    if(at EQUAL -1)
        list(APPEND problems
            "it didn't say that ${WASM} holds SDL's reader of ${kind}")
    endif()
endforeach()

if(problems)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The no-decoder check didn't find what it must, in "
        "a program known to hold both of SDL's readers of a picture's "
        "file:\n  ${report}\nIf SDL now says its readers' words otherwise, "
        "CheckNoDecoder.cmake must look for the new ones. It said:\n${said}")
endif()
message(STATUS "The no-decoder check found both of SDL's readers in "
    "${WASM}, as it must")
