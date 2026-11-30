# The page's licenses, from Part 4's review. The page's folder carries the
# font, Roboto Mono, whose licenses ask that their text goes with it, so
# the folder holds each of the font's license files, the .txt files beside
# it in third_party/RobotoMono, in later/licenses, byte for byte, as
# docs/WEB.md says; and since nothing the page shows needs them, they're
# in no list of the page's files, so the page never fetches them. CTest
# runs it in the web preset, on the page's folder, as page_licenses:
#
#     cmake -DPAGE=<the page's folder> -DFONT=<the font's folder>
#         -P tests/CheckPageLicenses.cmake
cmake_minimum_required(VERSION 3.25)

foreach(needed PAGE FONT)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "CheckPageLicenses.cmake needs -D${needed}, as "
            "its first comment says")
    endif()
    get_filename_component(${needed} "${${needed}}" ABSOLUTE)
endforeach()

set(problems "")
file(GLOB licenses RELATIVE "${FONT}" "${FONT}/*.txt")
list(SORT licenses)
if(NOT licenses)
    list(APPEND problems "${FONT} has no license files to carry")
endif()
foreach(name IN LISTS licenses)
    set(copy "${PAGE}/later/licenses/${name}")
    if(NOT EXISTS "${copy}")
        list(APPEND problems "${PAGE} has no later/licenses/${name}")
    else()
        file(SHA256 "${FONT}/${name}" wanted)
        file(SHA256 "${copy}" kept)
        if(NOT kept STREQUAL wanted)
            list(APPEND problems
                "${copy} isn't ${FONT}/${name}, byte for byte")
        endif()
    endif()
endforeach()

# The page's list of its files, in index.html, names none of them
if(EXISTS "${PAGE}/index.html")
    file(READ "${PAGE}/index.html" index)
    string(FIND "${index}" "licenses/" named)
    if(NOT named EQUAL -1)
        list(APPEND problems
            "${PAGE}/index.html names its licenses, so the page may fetch them")
    endif()
else()
    list(APPEND problems "${PAGE} has no index.html")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The page's licenses check found ${problemCount} "
        "problem(s):\n  ${report}")
endif()
list(LENGTH licenses count)
message(STATUS "The page's licenses check passed: ${PAGE} carries the "
    "font's ${count} license files, and fetches none of them")
