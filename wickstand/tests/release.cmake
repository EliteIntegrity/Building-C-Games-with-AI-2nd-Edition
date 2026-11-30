# Checks the release's two folders, as release.cmd makes them in
# out/release: that each holds just what it should, with every notice in
# its LICENSES.txt, each word for word as approved, and the version and
# the controls in its README.txt; that dumpbin can read the Windows
# folder's game and SDL3.dll, and finds they need no DLL but its own and
# Windows'; that its game, copied away from the project and started unseen
# and silent with only Windows' own folders on its PATH, reaches the title
# and plays on until stopped, leaving no crash log; and that the web
# folder's page, script and WebAssembly are each the one the web build
# made, the page loading the script and the script the WebAssembly. It
# names each fault it finds, and fails if it finds any.
#
# Run it from the game's folder, as release.cmd does, after making them:
#
#     cmake -D TOP=. -P tests/release.cmake
#
# WINDOWS and WEB name other folders to check, and BUILT the web build's
# folder of the game. Given PLANTED=ON, it copies the release's folders to
# the temp folder, plants a fault of each kind it looks for, and passes
# only if it finds exactly those, so that it can't pass by finding
# nothing; and given folders that hold nothing, it fails, as check.cmd
# sees.
#
# Each notice is approved by the SHA-256 hash of its text, under its
# heading, in tests/release/notices.txt. A notice that differs, as when
# Emscripten or SDL is updated, is a fault, and the check prints its line
# with its new hash, to put in that list once the text has been read and
# found right.
if(NOT TOP)
    set(TOP ".")
endif()
get_filename_component(TOP "${TOP}" ABSOLUTE)
file(STRINGS "${TOP}/src/rules/record.h" line
    REGEX "kGameVersion\\[\\] = \"[^\"]+\"")
string(REGEX MATCH "\"([^\"]+)\"" found "${line}")
set(version "${CMAKE_MATCH_1}")
if(NOT DEFINED WINDOWS)
    set(WINDOWS "${TOP}/out/release/Wickstand-${version}-windows")
endif()
if(NOT DEFINED WEB)
    set(WEB "${TOP}/out/release/Wickstand-${version}-web")
endif()
if(NOT DEFINED BUILT)
    set(BUILT "${TOP}/out/build/web/Wickstand")
endif()

# What each folder holds, and the notices approved for each, as
# "windows" or "web", a hash and a heading
set(windows_files LICENSES.txt README.txt SDL3.dll Wickstand.exe)
set(web_files LICENSES.txt README.txt index.html index.js index.wasm)
file(STRINGS "${TOP}/tests/release/notices.txt" approved
    REGEX "^(windows|web) [0-9a-f]+ ")

# Windows' own DLLs, which every copy of Windows 10 or later has, and so
# the only ones besides SDL3.dll that the game may need
set(windows_own "^(kernel32|user32|gdi32|shell32|advapi32|ole32|oleaut32|")
string(APPEND windows_own "winmm|imm32|version|setupapi|cfgmgr32|")
string(APPEND windows_own "hid|dinput8|dxgi|d3d11|d3d12|opengl32|")
string(APPEND windows_own "ws2_32|combase|api-ms-win-.*)\\.dll$")

# Adds a fault, in the words given, to the list of those found
# in the function that called it. It's a function, not a macro, so that
# the backslashes in a path it's given stay as they are
function(fault)
    string(JOIN "" words ${ARGN})
    string(REPLACE ";" "," words "${words}")
    set(faults ${faults} "${words}" PARENT_SCOPE)
endfunction()

# Checks that a folder holds just the files it should
function(check_holds folder expected faults_var)
    set(faults ${${faults_var}})
    file(GLOB held RELATIVE "${folder}" "${folder}/*")
    foreach(name IN LISTS expected)
        if(NOT name IN_LIST held)
            fault("${folder} lacks ${name}")
        endif()
    endforeach()
    foreach(name IN LISTS held)
        if(NOT name IN_LIST expected)
            fault("${folder} holds ${name}, which isn't the game's")
        endif()
    endforeach()
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

# Checks that a folder's LICENSES.txt holds each notice approved for its
# kind, under its heading, word for word: the text from its heading's
# rule to the next approved heading, or the end, must have the hash
# approved for it
function(check_notices folder kind faults_var)
    set(faults ${${faults_var}})
    if(NOT EXISTS "${folder}/LICENSES.txt")
        set(${faults_var} ${faults} PARENT_SCOPE)
        return()
    endif()
    file(READ "${folder}/LICENSES.txt" licenses)
    string(REPLACE "\r\n" "\n" licenses "${licenses}")
    string(LENGTH "${licenses}" end)
    set(headings "")
    set(hashes "")
    set(starts "")
    set(bodies "")
    set(listed FALSE)
    foreach(entry IN LISTS approved)
        string(REGEX MATCH "^([a-z]+) ([0-9a-f]+) (.+)$" matched "${entry}")
        if(NOT CMAKE_MATCH_1 STREQUAL kind)
            continue()
        endif()
        set(listed TRUE)
        set(hash "${CMAKE_MATCH_2}")
        set(heading "${CMAKE_MATCH_3}")
        string(LENGTH "${heading}" width)
        string(REPEAT "-" ${width} rule)
        set(top "\n\n${heading}\n${rule}\n\n")
        string(FIND "${licenses}" "${top}" at)
        if(at LESS 0)
            fault("${folder}/LICENSES.txt lacks the notice of ${heading}")
            continue()
        endif()
        string(LENGTH "${top}" length)
        math(EXPR body "${at} + ${length}")
        list(APPEND headings "${heading}")
        list(APPEND hashes "${hash}")
        list(APPEND starts "${at}")
        list(APPEND bodies "${body}")
    endforeach()
    if(NOT listed)
        fault("tests/release/notices.txt approves no notice for ${kind}")
    endif()
    list(LENGTH headings count)
    if(count EQUAL 0)
        set(${faults_var} ${faults} PARENT_SCOPE)
        return()
    endif()
    math(EXPR last "${count} - 1")
    foreach(i RANGE ${last})
        list(GET headings ${i} heading)
        list(GET hashes ${i} hash)
        list(GET bodies ${i} body)
        set(next ${end})
        foreach(start IN LISTS starts)
            if(start GREATER_EQUAL body AND start LESS next)
                set(next ${start})
            endif()
        endforeach()
        math(EXPR length "${next} - ${body}")
        string(SUBSTRING "${licenses}" ${body} ${length} text)
        string(SHA256 found "${text}")
        if(NOT found STREQUAL hash)
            fault("${folder}/LICENSES.txt: the notice of ${heading}, "
                "isn't its approved text")
            if(NOT PLANTED)
                message("release: once read and found right, its line in "
                    "tests/release/notices.txt is:\n${kind} ${found} "
                    "${heading}")
            endif()
        endif()
    endforeach()
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

# Checks that a folder's README.txt says the version and the controls
function(check_readme folder faults_var)
    set(faults ${${faults_var}})
    if(EXISTS "${folder}/README.txt")
        file(READ "${folder}/README.txt" readme)
        foreach(words IN ITEMS "Wickstand ${version}" "WASD" "Esc or P"
                "sound off or on" "F11")
            string(FIND "${readme}" "${words}" at)
            if(at LESS 0)
                fault("${folder}/README.txt doesn't say ${words}")
            endif()
        endforeach()
    endif()
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

# Checks that the game and SDL3.dll need no DLL but SDL3.dll and Windows'
# own, by what dumpbin, from Visual Studio's tools, says each imports, and
# that dumpbin could read each: it must end well and name a DLL, since
# every program for Windows needs one. A DLL needed is a line that holds
# its name alone, as dumpbin lists them, delay-loaded ones too
function(check_needs folder faults_var)
    set(faults ${${faults_var}})
    find_program(dumpbin dumpbin)
    if(NOT dumpbin)
        fault("there's no dumpbin, from Visual Studio's tools, to read "
            "what the game needs")
    endif()
    foreach(name IN ITEMS Wickstand.exe SDL3.dll)
        if(NOT dumpbin OR NOT EXISTS "${folder}/${name}")
            continue()
        endif()
        execute_process(COMMAND "${dumpbin}" /nologo /dependents
            "${folder}/${name}" OUTPUT_VARIABLE read ERROR_VARIABLE read
            RESULT_VARIABLE ended)
        if(NOT ended EQUAL 0)
            fault("dumpbin couldn't read ${folder}/${name} (it ended with "
                "\"${ended}\")")
            continue()
        endif()
        string(REPLACE "\r" "" read "${read}")
        string(REPLACE ";" "," read "${read}")
        string(REPLACE "\n" ";" lines "${read}")
        set(needs "")
        foreach(line IN LISTS lines)
            if(line MATCHES "^ +([A-Za-z0-9_.-]+\\.[dD][lL][lL]) *$")
                list(APPEND needs "${CMAKE_MATCH_1}")
            endif()
        endforeach()
        if(NOT needs)
            fault("dumpbin named no DLL that ${folder}/${name} needs, so "
                "it can't have read it")
        endif()
        string(TOLOWER "${name}" own)
        foreach(need IN LISTS needs)
            string(TOLOWER "${need}" need)
            if(need STREQUAL "sdl3.dll" OR need STREQUAL own OR
               need MATCHES "${windows_own}")
                continue()
            endif()
            fault("${folder}/${name} needs ${need}, which Windows doesn't "
                "have and the folder doesn't hold")
        endforeach()
    endforeach()
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

# Starts the Windows folder's game from a copy of the folder away from the
# project, in the temp folder, unseen and silent, with its save in a folder
# of its own there and only Windows' own folders on its PATH, so that a
# DLL it could find only in the developer's, such as Visual Studio's, isn't
# found. It checks that the game reaches the title, by its log, and plays
# on until it's stopped, after a few seconds, since nothing can press a
# key to end it, and that it leaves no crash log. A command given after
# the folder's list of faults is started in place of the game, as the
# planted faults' stand-ins are
function(check_starts folder faults_var)
    set(faults ${${faults_var}})
    set(command ${ARGN})
    if(NOT command AND NOT EXISTS "${folder}/Wickstand.exe")
        set(${faults_var} ${faults} PARENT_SCOPE)
        return()
    endif()
    string(RANDOM LENGTH 8 ALPHABET 0123456789abcdef id)
    file(TO_CMAKE_PATH "$ENV{TEMP}" temp)
    set(away "${temp}/wickstand-release-check-${id}")
    get_filename_component(name "${folder}" NAME)
    file(REMOVE_RECURSE "${away}")
    file(MAKE_DIRECTORY "${away}/save")
    file(COPY "${folder}" DESTINATION "${away}")
    if(NOT command)
        set(command "${away}/${name}/Wickstand.exe")
    endif()
    set(ENV{SDL_VIDEO_DRIVER} offscreen)
    set(ENV{SDL_AUDIO_DRIVER} dummy)
    set(path "$ENV{PATH}")
    file(TO_NATIVE_PATH "$ENV{SystemRoot}" root)
    set(ENV{PATH} "${root}\\System32;${root};${root}\\System32\\Wbem")
    execute_process(COMMAND ${command} --save-folder "${away}/save"
        WORKING_DIRECTORY "${away}/${name}" TIMEOUT 6
        OUTPUT_VARIABLE printed ERROR_VARIABLE logged
        RESULT_VARIABLE ended)
    set(ENV{PATH} "${path}")
    string(FIND "${logged}" "Wickstand ${version} drew its title" titled)
    if(titled LESS 0)
        string(STRIP "${logged}" logged)
        fault("${name}'s game, started away from the project, didn't "
            "reach the title (it ended with \"${ended}\", logging "
            "\"${logged}\")")
    elseif(NOT ended MATCHES "timeout")
        fault("${name}'s game ended by itself, with \"${ended}\", after "
            "it said it drew its title, where it should have played on "
            "until stopped")
    endif()
    if(EXISTS "${away}/save/crash.txt")
        fault("${name}'s game left a crash log as it started")
    endif()
    file(REMOVE_RECURSE "${away}")
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

# Checks that the web folder's page, script and WebAssembly are each the
# one the web build made, and so is every other file its page names,
# and that the page loads the script and the script the WebAssembly
function(check_page folder built faults_var)
    set(faults ${${faults_var}})
    if(NOT EXISTS "${folder}/index.html")
        set(${faults_var} ${faults} PARENT_SCOPE)
        return()
    endif()
    file(READ "${folder}/index.html" page)
    # Emscripten writes the page small, its attributes in quotes or not.
    # An address with a colon in it, such as https:, isn't the folder's
    string(REGEX MATCHALL "(src|href)=(\"[^\"]*\"|[^ >\"]+)" named
        "${page}")
    set(needs index.html index.js index.wasm)
    set(loaded "")
    foreach(attribute IN LISTS named)
        string(REGEX REPLACE "^[a-z]+=\"?([^\"]*)\"?$" "\\1" file
            "${attribute}")
        if(NOT file MATCHES ":")
            list(APPEND loaded "${file}")
        endif()
    endforeach()
    if(NOT "index.js" IN_LIST loaded)
        fault("${folder}/index.html doesn't load the game's script, "
            "index.js")
    endif()
    if(EXISTS "${folder}/index.js")
        file(READ "${folder}/index.js" script)
        string(FIND "${script}" "index.wasm" at)
        if(at LESS 0)
            fault("${folder}/index.js doesn't load index.wasm")
        endif()
    endif()
    list(APPEND needs ${loaded})
    list(REMOVE_DUPLICATES needs)
    foreach(file IN LISTS needs)
        if(NOT EXISTS "${folder}/${file}")
            fault("${folder} lacks ${file}, which its page needs")
        elseif(NOT EXISTS "${built}/${file}")
            fault("the web build has no ${file} to compare with")
        else()
            file(SHA256 "${folder}/${file}" ours)
            file(SHA256 "${built}/${file}" theirs)
            if(NOT ours STREQUAL theirs)
                fault("${folder}/${file} isn't the one the web build made")
            endif()
        endif()
    endforeach()
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

# Checks both folders, and lists the faults found
function(check_release windows web built faults_var)
    set(faults "")
    check_holds("${windows}" "${windows_files}" faults)
    check_notices("${windows}" windows faults)
    check_readme("${windows}" faults)
    check_needs("${windows}" faults)
    check_starts("${windows}" faults)
    check_holds("${web}" "${web_files}" faults)
    check_notices("${web}" web faults)
    check_readme("${web}" faults)
    check_page("${web}" "${built}" faults)
    set(${faults_var} ${faults} PARENT_SCOPE)
endfunction()

if(NOT PLANTED)
    check_release("${WINDOWS}" "${WEB}" "${BUILT}" faults)
    foreach(found IN LISTS faults)
        message("release: ${found}")
    endforeach()
    list(LENGTH faults count)
    if(count GREATER 0)
        message(FATAL_ERROR "release: ${count} faults in the release")
    endif()
    message(STATUS "release: both folders hold what they should, and the "
        "game started away from the project reached its title")
    return()
endif()

# The planted faults, in a file of their own beside the approved notices
include("${CMAKE_CURRENT_LIST_DIR}/release/planted.cmake")
