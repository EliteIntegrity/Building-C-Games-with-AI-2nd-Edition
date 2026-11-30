# The release check's planted faults, which tests/release.cmake includes
# given PLANTED=ON, using its checks: it plants a fault of each kind the
# check looks for in copies of the release's folders, in the temp folder,
# and passes only if the check finds exactly those, so that it can't pass
# by finding nothing.
#
# The faults are: a copy of each folder, with a file missing, one too
# many, a notice changed and another's body cut with its copyright left in
# the Windows LICENSES.txt, the README's version wrong, a game that never
# reaches its title and an SDL3.dll dumpbin can't read; in the web's, a
# notice changed and an LLVM section gone while the others stay, a page
# changed that still loads its script, and a script that loads no
# WebAssembly; and a third folder whose game needs the Debug runtime's
# DLLs, started as two stand-ins: one that says it drew its title and then
# ends with an error, and one that starts only where the PATH holds a
# folder outside Windows, as a game needing a DLL only the developer's
# computer has would
string(RANDOM LENGTH 8 ALPHABET 0123456789abcdef id)
file(TO_CMAKE_PATH "$ENV{TEMP}" temp)
set(plants "${temp}/wickstand-release-planted-${id}")
file(REMOVE_RECURSE "${plants}")
file(COPY "${WINDOWS}" "${WEB}" DESTINATION "${plants}")
get_filename_component(windows_name "${WINDOWS}" NAME)
get_filename_component(web_name "${WEB}" NAME)
set(windows "${plants}/${windows_name}")
set(web "${plants}/${web_name}")
set(debug "${plants}/debug-game")

# Cuts a file's text from the first of some words after an anchor up to,
# but not including, the first of some others after them
function(plant_cut path anchor from to)
    file(READ "${path}" text)
    string(FIND "${text}" "${anchor}" at)
    string(SUBSTRING "${text}" ${at} -1 after)
    string(FIND "${after}" "${from}" start)
    string(SUBSTRING "${after}" ${start} -1 rest)
    string(FIND "${rest}" "${to}" length)
    if(at LESS 0 OR start LESS 0 OR length LESS 0)
        message(FATAL_ERROR "release: can't plant a cut in ${path} at "
            "${anchor}")
    endif()
    math(EXPR start "${at} + ${start}")
    string(SUBSTRING "${text}" 0 ${start} head)
    string(SUBSTRING "${rest}" ${length} -1 tail)
    file(WRITE "${path}" "${head}${tail}")
endfunction()

file(COPY_FILE "${TOP}/out/build/windows-release/replay.exe"
    "${windows}/Wickstand.exe")
file(WRITE "${windows}/SDL3.dll" "not a DLL\n")
file(WRITE "${windows}/notes.txt" "not the game's\n")
file(READ "${windows}/LICENSES.txt" text)
string(REPLACE "Adrien Descamps" "someone" text "${text}")
file(WRITE "${windows}/LICENSES.txt" "${text}")
set(stb "stb_image, SDL's code for reading PNG and JPEG pictures, under the \
MIT license, the first of the two it offers")
plant_cut("${windows}/LICENSES.txt" "${stb}" "Permission is hereby granted"
    "ALTERNATIVE B")
file(READ "${windows}/README.txt" text)
string(REPLACE "Wickstand ${version}" "Wickstand 9.9.9" text "${text}")
file(WRITE "${windows}/README.txt" "${text}")
file(REMOVE "${web}/README.txt")
file(READ "${web}/LICENSES.txt" text)
string(REPLACE "Rich Felker" "someone" text "${text}")
file(WRITE "${web}/LICENSES.txt" "${text}")
set(abi "libc++abi, LLVM's support for C++")
plant_cut("${web}/LICENSES.txt" "\n\n\n${abi}" "\n\n\n${abi}"
    "\n\n\ncompiler-rt")
file(READ "${web}/index.js" text)
string(REPLACE "index.wasm" "other.wasm" text "${text}")
file(WRITE "${web}/index.js" "${text}")
file(APPEND "${web}/index.html" "<!-- a page left from another build -->\n")
file(COPY "${WINDOWS}/" DESTINATION "${debug}")
file(COPY_FILE "${TOP}/out/build/windows-debug/Wickstand.exe"
    "${debug}/Wickstand.exe")
file(WRITE "${plants}/title-then-error.cmake"
    "message(\"Wickstand ${version} drew its title\")\n"
    "message(FATAL_ERROR \"and then stopped\")\n")
file(WRITE "${plants}/needs-the-path.cmake" [=[
file(TO_CMAKE_PATH "$ENV{SystemRoot}" root)
string(TOLOWER "${root}" root)
set(outside FALSE)
foreach(folder IN LISTS ENV{PATH})
    file(TO_CMAKE_PATH "${folder}" folder)
    string(TOLOWER "${folder}" folder)
    if(folder AND NOT folder MATCHES "^${root}")
        set(outside TRUE)
    endif()
endforeach()
if(NOT outside)
    message(FATAL_ERROR "couldn't find a DLL it needs")
endif()
]=] "message(\"Wickstand ${version} drew its title\")\n" [=[
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 9
    OUTPUT_QUIET ERROR_QUIET)
]=])
check_release("${windows}" "${web}" "${BUILT}" found)
set(faults "${found}")
check_needs("${debug}" faults)
check_starts("${debug}" faults
    "${CMAKE_COMMAND}" -P "${plants}/title-then-error.cmake")
check_starts("${debug}" faults
    "${CMAKE_COMMAND}" -P "${plants}/needs-the-path.cmake")
set(found "${faults}")
file(REMOVE_RECURSE "${plants}")

# What each plant must be found as. One that ends with * is found by its
# words before the *, as often as it comes, though at least once, since
# what follows them is the stand-in's or dumpbin's own
set(untitled "'s game, started away from the project, didn't reach the \
title")
set(expected
    "${windows} holds notes.txt, which isn't the game's"
    "${windows}/LICENSES.txt: the notice of yuv2rgb, SDL's code for turning \
YUV pictures into RGB, isn't its approved text"
    "${windows}/LICENSES.txt: the notice of ${stb}, isn't its approved text"
    "${windows}/README.txt doesn't say Wickstand ${version}"
    "dumpbin couldn't read ${windows}/SDL3.dll*"
    "${windows_name}${untitled}*"
    "${web} lacks README.txt"
    "${web}/LICENSES.txt: the notice of musl, Emscripten's C library, isn't \
its approved text"
    "${web}/LICENSES.txt lacks the notice of ${abi}"
    "${web}/index.js doesn't load index.wasm"
    "${web}/index.js isn't the one the web build made"
    "${web}/index.html isn't the one the web build made"
    "${debug}/Wickstand.exe needs *"
    "debug-game's game ended by itself, with \"1\", after it said it drew \
its title, where it should have played on until stopped"
    "debug-game${untitled}*")
set(missed "")
foreach(fault IN LISTS expected)
    if(fault MATCHES "\\*$")
        string(REGEX REPLACE "\\*$" "" words "${fault}")
        set(seen FALSE)
        foreach(one IN LISTS found)
            string(FIND "${one}" "${words}" at)
            if(at EQUAL 0)
                list(REMOVE_ITEM found "${one}")
                set(seen TRUE)
            endif()
        endforeach()
    else()
        list(FIND found "${fault}" at)
        set(seen FALSE)
        if(at GREATER_EQUAL 0)
            list(REMOVE_AT found ${at})
            set(seen TRUE)
        endif()
    endif()
    if(NOT seen)
        list(APPEND missed "${fault}")
    endif()
endforeach()
foreach(fault IN LISTS missed)
    message("release: missed the planted fault: ${fault}")
endforeach()
foreach(fault IN LISTS found)
    message("release: found a fault that wasn't planted: ${fault}")
endforeach()
if(missed OR found)
    message(FATAL_ERROR "release: the check didn't find just the faults "
        "planted")
endif()
message(STATUS "release: the check found every planted fault, and no "
    "other")
