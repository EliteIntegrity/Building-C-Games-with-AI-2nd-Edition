# The pictures' copies check, from Chapter 24, as docs/WEB.md says: the
# copies for the browser in assets/web/pictures are the pictures' script's,
# made from the pictures as they are now. CTest runs it in the web preset as
#
#     cmake -DPYTHON=<a Python with Pillow> -DROOT=<the project folder>
#         -DWORK=<a folder in the build folder> -P tests/CheckWebPictures.cmake
#
# It runs tests/MakeWebPictures.py on assets/pictures, making every copy
# again in WORK, and fails unless the copies made there and the committed
# ones are the same files, with the same names, byte for byte.
cmake_minimum_required(VERSION 3.25)

foreach(needed PYTHON ROOT WORK)
    if(NOT DEFINED ${needed} OR "${${needed}}" MATCHES "NOTFOUND$")
        message(FATAL_ERROR "The pictures' copies check needs ${needed}, "
            "as its first comment says: a Python with Pillow, the project's "
            "folder and a folder to work in")
    endif()
endforeach()

get_filename_component(ROOT "${ROOT}" ABSOLUTE)
set(committed "${ROOT}/assets/web/pictures")
file(REMOVE_RECURSE "${WORK}")
execute_process(
    COMMAND "${PYTHON}" "${ROOT}/tests/MakeWebPictures.py"
        "${ROOT}/assets/pictures" "${WORK}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "The pictures' script couldn't make the copies, "
        "with ${PYTHON}: it exited with ${code}, saying ${out}${err}")
endif()

# The same names, and the same bytes for each
file(GLOB_RECURSE made RELATIVE "${WORK}" LIST_DIRECTORIES false
    "${WORK}/*")
file(GLOB_RECURSE kept RELATIVE "${committed}" LIST_DIRECTORIES false
    "${committed}/*")
list(SORT made)
list(SORT kept)
set(problems "")
foreach(file IN LISTS made)
    if(NOT file IN_LIST kept)
        list(APPEND problems "${file} is made, but isn't in ${committed}")
        continue()
    endif()
    file(SHA256 "${WORK}/${file}" new)
    file(SHA256 "${committed}/${file}" old)
    if(NOT new STREQUAL old)
        list(APPEND problems "${file} isn't the copy the script makes now")
    endif()
endforeach()
foreach(file IN LISTS kept)
    if(NOT file IN_LIST made)
        list(APPEND problems "${file} is in ${committed}, but isn't made")
    endif()
endforeach()
list(LENGTH made count)
if(count EQUAL 0)
    list(APPEND problems "the script made no copies at all")
endif()

if(problems)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The pictures' copies aren't the script's:\n  "
        "${report}\nMake them again with: python tests/MakeWebPictures.py "
        "assets/pictures assets/web/pictures")
endif()
message(STATUS "The pictures' copies check passed: ${count} copies, each "
    "the script's, byte for byte")
