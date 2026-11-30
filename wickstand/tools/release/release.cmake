# Makes the release's two folders from the builds release.cmd has made, in
# out/release, each named by the game's version: Wickstand-0.6.0-windows,
# from windows-release, with the game and SDL3.dll, and
# Wickstand-0.6.0-web, from web, with the game's page, script and
# WebAssembly. Each also gets a LICENSES.txt of every notice the parts it
# ships ask for, each saying which copy it was read from, and a short
# README.txt for players, with the controls.
#
# The notices come only from the copies on this computer, never from the
# internet: SDL's own from its package in third_party/SDL3, the code SDL
# carries from the source Emscripten built the web's SDL from, Emscripten's
# own from its files, all in the folder EMSDK names, which it only reads,
# and the MIT license's standard text from tools/release/MIT.txt, for the
# parts whose files name that license without its words. Run it from the
# game's folder, once Emscripten's tools are set up, as release.cmd does:
#
#     cmake -D TOP=. -P tools/release/release.cmake
#
# OUT names another folder to make them in. What each folder carries, and
# how that's known, is under "The inventory" below; the check of the
# release, tests/release.cmake, holds each notice to its approved text.
if(NOT TOP)
    set(TOP ".")
endif()
get_filename_component(TOP "${TOP}" ABSOLUTE)
set(release "${TOP}/out/release")
if(OUT)
    get_filename_component(release "${OUT}" ABSOLUTE)
endif()
file(TO_CMAKE_PATH "$ENV{EMSDK}" EMSDK)
if(NOT EMSDK)
    message(FATAL_ERROR "release: Emscripten's tools aren't set up, so "
        "the web's notices can't be found; run release.cmd")
endif()
set(emscripten "${EMSDK}/upstream/emscripten")

# The game's version, from the one place it's written
file(STRINGS "${TOP}/src/rules/record.h" line
    REGEX "kGameVersion\\[\\] = \"[^\"]+\"")
string(REGEX MATCH "\"([^\"]+)\"" found "${line}")
set(version "${CMAKE_MATCH_1}")
if(NOT version)
    message(FATAL_ERROR "release: no kGameVersion in src/rules/record.h")
endif()

# The source of the SDL that Emscripten built the web's from, the only SDL
# source on this computer, and the version of SDL3.dll, from its package
file(GLOB sdl_source LIST_DIRECTORIES true
    "${emscripten}/cache/ports/sdl3/SDL-release-*")
list(LENGTH sdl_source sdl_sources)
if(NOT sdl_sources EQUAL 1)
    message(FATAL_ERROR "release: expected one SDL source in "
        "${emscripten}/cache/ports/sdl3, and found ${sdl_sources}")
endif()
get_filename_component(sdl_web_version "${sdl_source}" NAME)
string(REPLACE "SDL-release-" "" sdl_web_version "${sdl_web_version}")
file(STRINGS "${TOP}/third_party/SDL3/include/SDL3/SDL_version.h" numbers
    REGEX "#define SDL_(MAJOR|MINOR|MICRO)_VERSION +[0-9]+")
string(REGEX REPLACE "[^;]*VERSION +([0-9]+)" "\\1" numbers "${numbers}")
list(JOIN numbers "." sdl_windows_version)

# Reads a file of notices whole, or fails, naming it
function(notice_text path variable)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "release: ${path}, a notice, isn't there")
    endif()
    file(READ "${path}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    set(${variable} "${text}" PARENT_SCOPE)
endfunction()

# Reads the comment of a file of source code that holds its notice, the
# one around some words of it, from its /* to its */, or fails, naming the
# file
function(notice_comment path words variable)
    notice_text("${path}" text)
    string(FIND "${text}" "${words}" at)
    if(at LESS 0)
        message(FATAL_ERROR "release: ${path} doesn't say ${words}")
    endif()
    string(SUBSTRING "${text}" 0 ${at} before)
    string(FIND "${before}" "/*" from REVERSE)
    string(SUBSTRING "${text}" ${at} -1 after)
    string(FIND "${after}" "*/" to)
    if(from LESS 0 OR to LESS 0)
        message(FATAL_ERROR "release: ${path} has no comment around ${words}")
    endif()
    math(EXPR length "${at} + ${to} + 2 - ${from}")
    string(SUBSTRING "${text}" ${from} ${length} comment)
    set(${variable} "${comment}" PARENT_SCOPE)
endfunction()

# Returns the copyright lines of files that name their license only by its
# SPDX name, or by some words given instead, each line once, or fails,
# naming a file that names another license or none
function(copyrights variable license)
    set(lines "")
    foreach(path IN LISTS ARGN)
        notice_text("${path}" text)
        string(FIND "${text}" "${license}" at)
        string(REGEX MATCH "Copyright [^\n]*[A-Za-z.]" line "${text}")
        if(at LESS 0 OR NOT line)
            message(FATAL_ERROR "release: ${path} doesn't name ${license} "
                "with its copyright")
        endif()
        list(APPEND lines "${line}")
    endforeach()
    list(REMOVE_DUPLICATES lines)
    list(JOIN lines "\n" lines)
    set(${variable} "${lines}" PARENT_SCOPE)
endfunction()

# Adds a part's notice to the text of a LICENSES.txt, under a heading that
# says what the part is, and a line that says which copy it was read from
function(add_notice variable heading from text)
    string(LENGTH "${heading}" width)
    string(REPEAT "-" ${width} rule)
    string(STRIP "${text}" text)
    set(${variable}
        "${${variable}}\n\n${heading}\n${rule}\n\n${from}\n\n${text}\n"
        PARENT_SCOPE)
endfunction()

# The MIT license's standard text, and the Apache License 2.0's, as LLVM's
# license holds it before LLVM's exceptions to it
notice_text("${TOP}/tools/release/MIT.txt" mit)
notice_text("${emscripten}/system/lib/libcxx/LICENSE.TXT" llvm)
string(FIND "${llvm}" "                                 Apache License" from)
string(FIND "${llvm}" "END OF TERMS AND CONDITIONS" to)
if(from LESS 0 OR to LESS from)
    message(FATAL_ERROR "release: LLVM's license holds no Apache License")
endif()
math(EXPR length "${to} + 27 - ${from}")
string(SUBSTRING "${llvm}" ${from} ${length} apache)

# What SDL carries, read once from its source, which says what it's under
set(src "${sdl_source}/src")
set(khronos "${src}/video/khronos")
set(sdl_include "${sdl_source}/include/SDL3")
notice_text("${src}/hidapi/LICENSE.txt" hidapi_choice)
notice_text("${src}/hidapi/LICENSE-bsd.txt" hidapi_bsd)
notice_text("${src}/video/yuv2rgb/LICENSE" yuv2rgb)
notice_comment("${khronos}/KHR/khrplatform.h" "Copyright" khrplatform)
notice_comment("${src}/libm/e_sqrt.c" "Copyright" sun)
notice_comment("${sdl_include}/SDL_opengl.h" "Brian Paul" mesa)
notice_text("${src}/video/stb_image.h" stb)
string(FIND "${stb}" "This software is available under 2 licenses" from)
if(from LESS 0)
    message(FATAL_ERROR "release: stb_image.h's license isn't at its end")
endif()
string(SUBSTRING "${stb}" ${from} -1 stb)
string(REGEX REPLACE "\\*/[ \n]*$" "" stb "${stb}")
file(GLOB vk_video "${khronos}/vk_video/*.h")
copyrights(vulkan "SPDX-License-Identifier: Apache-2.0"
    "${khronos}/vulkan/vk_platform.h" "${khronos}/vulkan/vulkan_core.h"
    "${khronos}/vulkan/vulkan_win32.h" ${vk_video})
copyrights(egl "SPDX-License-Identifier: Apache-2.0"
    "${khronos}/EGL/eglplatform.h" "${khronos}/EGL/egl.h"
    "${khronos}/EGL/eglext.h" "${khronos}/GLES2/gl2platform.h")
copyrights(gles "SPDX-License-Identifier: MIT"
    "${khronos}/GLES2/gl2.h" "${khronos}/GLES2/gl2ext.h")
copyrights(gl "SPDX-License-Identifier: MIT"
    "${khronos}/GLES2/gl2.h" "${sdl_include}/SDL_opengl_glext.h")
copyrights(directx "Licensed under the MIT license"
    "${src}/video/directx/d3d12.h" "${src}/video/directx/d3d12sdklayers.h")
notice_text("${emscripten}/system/lib/dlmalloc.c" dlmalloc)
string(FIND "${dlmalloc}" "released to the public domain" at)
if(at LESS 0)
    message(FATAL_ERROR "release: Emscripten's dlmalloc.c isn't in the "
        "public domain, as its notice was")
endif()

# The heading of each folder's LICENSES.txt
function(licenses_heading variable what)
    set(title "Wickstand ${version}: the notices of the parts made by others")
    string(LENGTH "${title}" width)
    string(REPEAT "=" ${width} rule)
    set(credit "Made by John Horton for the book Building C++ Games with "
        "AI, GameCodeSchool.com. Its code is shared in the book's "
        "repository, on that repository's terms.")
    string(JOIN "" credit ${credit})
    set(${variable} "${title}\n${rule}\n\n${credit}\n\n${what}"
        PARENT_SCOPE)
endfunction()

# The inventory. SDL3.dll is SDL's own build for Windows, whose package
# holds SDL's notice alone, so the notices of the code it carries are read
# from the only SDL source on this computer, Emscripten's, of an earlier
# 3.4, and each says so. The lead confirmed them against SDL 3.4.4's own
# source, release-3.4.4-0-g5848e584a, the revision SDL3.dll carries, on
# November 30: every notice read here is the same in it, byte for byte, as
# evidence\ch31\sdl-3.4.4-notices.md, beside the game's folder, records.
# The code is SDL's backends for Windows, by SDL's
# config for Windows in that source: HIDAPI's for game controllers, Vulkan
# and Direct3D 12, OpenGL and OpenGL ES through EGL, with the headers each
# needs; and since SDL3.dll imports no C runtime, by dumpbin, SDL's own C
# library, fdlibm's math and Doug Lea's malloc among it. The headers that
# SDL3.dll's package holds of those, its OpenGL ones, are the same, byte
# for byte, as that source's
set(windows_from "Read from the source of SDL ${sdl_web_version}, as \
Emscripten keeps it, and confirmed, byte for byte, against the source of \
SDL ${sdl_windows_version}, which SDL3.dll is built from, and whose \
package holds only SDL's own notice.")
licenses_heading(windows_licenses "This copy of Wickstand, for Windows, \
is made with SDL ${sdl_windows_version}, in SDL3.dll, which carries the \
code of others below, each under its own license. Their notices follow \
in full, as each asks, each with the copy it was read from. Wickstand's \
own code, pictures, font and sounds, in Wickstand.exe, are made in its \
own code, and none of these notices covers them. Wickstand.exe also holds \
Microsoft's Visual C++ runtime, built into it by Visual Studio.")
notice_text("${TOP}/third_party/SDL3/LICENSE.txt" sdl_windows)
add_notice(windows_licenses
    "SDL ${sdl_windows_version}, the Simple DirectMedia Layer, in SDL3.dll"
    "Read from SDL ${sdl_windows_version}'s own package." "${sdl_windows}")
add_notice(windows_licenses
    "HIDAPI, SDL's code for game controllers, which SDL uses under the \
BSD-style license, the second of the three it offers" "${windows_from}"
    "${hidapi_choice}\n\n${hidapi_bsd}")
add_notice(windows_licenses
    "yuv2rgb, SDL's code for turning YUV pictures into RGB"
    "${windows_from}" "${yuv2rgb}")
add_notice(windows_licenses
    "SDL's math library, from Sun Microsystems' fdlibm" "${windows_from}"
    "${sun}")
add_notice(windows_licenses
    "stb_image, SDL's code for reading PNG and JPEG pictures, under the \
MIT license, the first of the two it offers" "${windows_from}" "${stb}")
add_notice(windows_licenses
    "Khronos's platform header, for SDL's OpenGL ES and EGL"
    "${windows_from}" "${khrplatform}")
add_notice(windows_licenses
    "Khronos's OpenGL and OpenGL ES headers, under the MIT license"
    "${windows_from}" "${gl}\n\n${mit}")
add_notice(windows_licenses
    "Khronos's Vulkan headers, for SDL's Vulkan, under the Apache License, \
Version 2.0" "${windows_from}" "${vulkan}\n\n${apache}")
add_notice(windows_licenses
    "Khronos's EGL headers, for SDL's OpenGL ES, under the Apache License, \
Version 2.0" "${windows_from}" "${egl}\n\n${apache}")
add_notice(windows_licenses "Mesa's OpenGL header, for SDL's OpenGL"
    "${windows_from}" "${mesa}")
add_notice(windows_licenses
    "Microsoft's DirectX headers, for SDL's Direct3D 12, under the MIT \
license" "${windows_from}" "${directx}\n\n${mit}")
add_notice(windows_licenses "Code in the public domain" "${windows_from}"
    "SDL also carries code that its authors put in the public domain, \
which asks for no notice: Doug Lea's malloc, miniz, and the checks of sums \
in its CRC code.")

# The web's inventory, by the recipe Emscripten builds its SDL by,
# tools/ports/sdl3.py, and the config it builds it with: no backend for
# HIDAPI, whose own code is left out, so only SDL's code around it is
# built; no Vulkan or Direct3D; OpenGL ES through EGL, for WebGL; and
# HAVE_MALLOC, so SDL's copy of Doug Lea's malloc is left out, and its
# math library is never built. The allocator the WebAssembly carries is
# Emscripten's own copy of Doug Lea's malloc, its default, since the web
# build names no other with -sMALLOC. And Emscripten's own code, its C
# library from musl, and LLVM's C++ library, its support and the compiler's
# own, are built into the WebAssembly
set(web_from "Read from the source of SDL ${sdl_web_version}, as \
Emscripten keeps it, the one it built this SDL from.")
set(emscripten_from "Read from Emscripten's own files.")
licenses_heading(web_licenses "This copy of Wickstand, for the browser, \
is made with SDL ${sdl_web_version} and Emscripten, both built into \
index.js and index.wasm, which carry the code of others below, each \
under its own license. Their notices follow in full, as each asks, each \
with the copy it was read from. Wickstand's own code, pictures, font and \
sounds are made in its own code, and none of these notices covers them.")
notice_text("${sdl_source}/LICENSE.txt" sdl_web)
add_notice(web_licenses "SDL ${sdl_web_version}, the Simple DirectMedia \
Layer" "${web_from}" "${sdl_web}")
add_notice(web_licenses
    "yuv2rgb, SDL's code for turning YUV pictures into RGB" "${web_from}"
    "${yuv2rgb}")
add_notice(web_licenses
    "stb_image, SDL's code for reading PNG and JPEG pictures, under the \
MIT license, the first of the two it offers" "${web_from}" "${stb}")
add_notice(web_licenses
    "Khronos's platform header, for SDL's OpenGL ES and EGL" "${web_from}"
    "${khrplatform}")
add_notice(web_licenses
    "Khronos's OpenGL ES headers, for SDL's WebGL, under the MIT license"
    "${web_from}" "${gles}\n\n${mit}")
add_notice(web_licenses
    "Khronos's EGL headers, for SDL's WebGL, under the Apache License, \
Version 2.0" "${web_from}" "${egl}\n\n${apache}")
add_notice(web_licenses "Code in the public domain"
    "Read from the source of SDL ${sdl_web_version}, as Emscripten keeps \
it, and from Emscripten's own files."
    "SDL also carries code that its authors put in the public domain, \
which asks for no notice: miniz, and the checks of sums in its CRC code. \
So does Emscripten: its allocator, the one this copy of Wickstand uses, \
is its own copy of Doug Lea's malloc, dlmalloc.")
notice_text("${emscripten}/LICENSE" emscripten_license)
add_notice(web_licenses "Emscripten, its JavaScript and its libraries"
    "${emscripten_from}" "${emscripten_license}")
notice_text("${emscripten}/system/lib/libc/musl/COPYRIGHT" musl)
add_notice(web_licenses "musl, Emscripten's C library" "${emscripten_from}"
    "${musl}")
foreach(part IN ITEMS libcxx libcxxabi compiler-rt)
    notice_text("${emscripten}/system/lib/${part}/LICENSE.TXT" llvm)
    if(part STREQUAL "libcxx")
        set(name "libc++, LLVM's C++ library")
    elseif(part STREQUAL "libcxxabi")
        set(name "libc++abi, LLVM's support for C++")
    else()
        set(name "compiler-rt, LLVM's compiler's own library")
    endif()
    add_notice(web_licenses "${name}" "${emscripten_from}" "${llvm}")
endforeach()

# Makes a folder of the release afresh, from files of a build and the
# notices and README given, and says what it holds
function(make_folder folder licenses readme)
    file(REMOVE_RECURSE "${folder}")
    file(MAKE_DIRECTORY "${folder}")
    foreach(file IN LISTS ARGN)
        if(NOT EXISTS "${file}")
            message(FATAL_ERROR "release: ${file} isn't built")
        endif()
        file(COPY "${file}" DESTINATION "${folder}")
    endforeach()
    file(WRITE "${folder}/LICENSES.txt" "${licenses}")
    set(VERSION "${version}")
    configure_file("${TOP}/tools/release/${readme}" "${folder}/README.txt"
        @ONLY NEWLINE_STYLE CRLF)
    file(GLOB held RELATIVE "${folder}" "${folder}/*")
    list(SORT held)
    list(JOIN held ", " held)
    message(STATUS "release: made ${folder}, holding ${held}")
endfunction()

# Each folder takes just the files it ships, named one by one, so that
# nothing else a build left beside them goes too
set(windows_build "${TOP}/out/build/windows-release")
make_folder("${release}/Wickstand-${version}-windows" "${windows_licenses}"
    README-windows.txt
    "${windows_build}/Wickstand.exe" "${windows_build}/SDL3.dll")
set(site "${TOP}/out/build/web/Wickstand")
make_folder("${release}/Wickstand-${version}-web" "${web_licenses}"
    README-web.txt
    "${site}/index.html" "${site}/index.js" "${site}/index.wasm")
