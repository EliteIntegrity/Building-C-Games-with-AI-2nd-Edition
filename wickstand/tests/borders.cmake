# The check of borders and habits. It reads every source file in a folder
# of parts, and fails when an #include crosses the parts table in
# docs/ARCHITECTURE.md or reaches past a part's front, or when base or the
# rules use something that could make a run differ between builds: a
# <cmath> function that isn't exact, two random draws in one statement,
# std's random numbers, an unordered container or a clock. It also fails
# when it finds no source file at all, since a check that passes on
# nothing is telling a lie.
#
# Given -D BOT=<folder> as well, it reads the bot's files there too, and
# fails when what the bot sees, sight.h, holds anything but base's and the
# standard library's, so that nothing behind the screen can reach the bot
# through it; when the bot's rules, bot.h and bot.cpp, include anything but
# what it sees, flow's commands and base, or base's random numbers, since
# the bot has no chance of its own; when any of its files includes more of
# the parts than flow's, the rules' and base's fronts; and when any breaks
# a habit the rules keep, so that it gives the same commands on every
# build. A header of the game's is held to these whether its #include
# writes it in quotes or angle brackets. It fails, too, when that folder
# holds no source file.
#
# CTest runs it as
#
#     cmake -D SRC=<folder> -D BOT=<folder> -P tests/borders.cmake
#
# Each folder may be named in full or from wherever the check is run.
# Given -D EXPECT=<file> as well, it passes only if the faults it finds are
# exactly the lines of that file. That's how it shows it finds them.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED SRC)
    message(FATAL_ERROR "Name the folder to check, with -D SRC=<folder>")
endif()

# The folder and the file of faults named in full, with forward slashes,
# since file(GLOB) can make paths relative only to a folder named in full.
# A path that isn't full is taken from wherever the check is run
cmake_path(SET SRC NORMALIZE "${SRC}")
cmake_path(ABSOLUTE_PATH SRC NORMALIZE)
string(REGEX REPLACE "([^:/])/+$" "\\1" SRC "${SRC}")
if(DEFINED EXPECT)
    cmake_path(SET EXPECT NORMALIZE "${EXPECT}")
    cmake_path(ABSOLUTE_PATH EXPECT NORMALIZE)
endif()
if(DEFINED BOT)
    cmake_path(SET BOT NORMALIZE "${BOT}")
    cmake_path(ABSOLUTE_PATH BOT NORMALIZE)
    string(REGEX REPLACE "([^:/])/+$" "\\1" BOT "${BOT}")
endif()

# The seven parts, and the others each one may use
set(parts app look sound flow art rules base)
set(uses_app look sound flow art rules base)
set(uses_look flow rules art base)
set(uses_sound flow rules base)
set(uses_flow rules base)
set(uses_art base)
set(uses_rules base)
set(uses_base "")

# Each part's front: the headers the other parts may include. Base's front
# is all of its headers, and no part may include the app's
set(front_look look.h words.h)
set(front_sound sound.h)
set(front_flow flow.h commands.h device.h layout.h save.h arc.h shown.h
    crash.h)
set(front_art art.h)
set(front_rules run.h world.h events.h tuning.h record.h)
set(front_app "")

# The parts that may use SDL
set(sdl_parts app look)

# The part that may use Emscripten's own headers, since everything the
# browser does differently lives in it
set(emscripten_parts app)

# The parts whose answers must be the same, to the bit, on every build
set(steady_parts rules base)

# The bot's files: what it sees, which may hold only base's and the
# standard library's; its rules, which may include only what it sees,
# flow's commands and base, but never base's random numbers; and the parts
# all of its files may use, by their fronts
set(bot_sight sight.h)
set(bot_rules bot.h bot.cpp)
set(bot_rules_see bot/sight.h bot/bot.h flow/commands.h)
set(bot_uses flow rules base)

# The functions that can give other answers on other builds: <cmath>'s
# that aren't exact, fma, which fuses a multiply and an add, and rand.
# Each may end in f or l, as sinf and sinl do. std::lerp, which has no such
# versions, is looked for on its own, since base has a lerpf of its own
set(unsteady_calls
    sin cos tan asin acos atan atan2 sinh cosh tanh asinh acosh atanh
    exp exp2 expm1 log log10 log2 log1p logb ilogb pow cbrt hypot
    erf erfc tgamma lgamma fma rand srand
    assoc_laguerre assoc_legendre beta comp_ellint_1 comp_ellint_2
    comp_ellint_3 cyl_bessel_i cyl_bessel_j cyl_bessel_k cyl_neumann
    ellint_1 ellint_2 ellint_3 expint hermite laguerre legendre
    riemann_zeta sph_bessel sph_legendre sph_neumann)
list(JOIN unsteady_calls "|" unsteady_calls)

# A call to one of them, with or without std:: or :: in front
set(unsteady_call
    "(^|[^A-Za-z0-9_.:>])(((std)?::)?(${unsteady_calls})[fl]?|std::lerp)")
string(APPEND unsteady_call "[ \t\n]*\\(")

# The headers the steady parts can't include: std's random numbers, the
# unordered containers and the clocks
set(unsteady_headers random unordered_map unordered_set chrono ctime time.h)

# Rng's members, each of which draws a random number from its stream
set(draws next unit range between chance direction)
list(JOIN draws "|" draws)

# Sets out to a list of words, joined with commas and a last "and"
function(join_words out)
    set(words ${ARGN})
    list(LENGTH words count)
    if(count GREATER 1)
        list(POP_BACK words last)
        list(JOIN words ", " head)
        set(${out} "${head} and ${last}" PARENT_SCOPE)
    else()
        set(${out} "${words}" PARENT_SCOPE)
    endif()
endfunction()

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# Adds a fault for each habit a file breaks that could make a run, or the
# bot's commands, differ between builds: a function that can give other
# answers, or two random draws in one statement. The file is read at its
# path and named in each fault as it's shown
function(check_habits path shown_file)
    # Only code counts, so comments and quoted text are taken out, and
    # square brackets become round ones, since CMake's lists treat them
    # specially
    file(READ "${path}" code)
    string(REPLACE "\r" "" code "${code}")
    string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" "" code "${code}")
    string(REGEX REPLACE "//[^\n]*" "" code "${code}")
    string(REGEX REPLACE "'([^'\\\\\n]|\\\\.)'" "''" code "${code}")
    string(REGEX REPLACE "\"([^\"\\\\\n]|\\\\.)*\"" "\"\"" code
        "${code}")
    string(REPLACE "[" "(" code "${code}")
    string(REPLACE "]" ")" code "${code}")

    # No function that can give other answers on other builds
    string(REPLACE ";" "\n" flat "${code}")
    string(REGEX MATCHALL "${unsteady_call}" calls "${flat}")
    foreach(call IN LISTS calls)
        string(REGEX REPLACE "^[^A-Za-z:]*" "" call "${call}")
        string(REGEX REPLACE "[ \t\n]*\\($" "" call "${call}")
        fault("${shown_file}: calls ${call}, which can give other "
            "answers on other builds")
    endforeach()

    # No two random draws in one statement, since C++ leaves the order of
    # the two to the compiler
    string(REPLACE "{" ";" statements "${code}")
    string(REPLACE "}" ";" statements "${statements}")
    foreach(statement IN LISTS statements)
        string(REGEX MATCHALL "(\\.|->)[ \t\n]*(${draws})[ \t\n]*\\("
            found "${statement}")
        list(LENGTH found count)
        if(count GREATER 1)
            string(REGEX REPLACE "[ \t\n]+" " " shown "${statement}")
            string(STRIP "${shown}" shown)
            string(SUBSTRING "${shown}" 0 60 shown)
            fault("${shown_file}: makes ${count} random draws in "
                "one statement: ${shown}")
        endif()
    endforeach()
    set(faults ${faults} PARENT_SCOPE)
endfunction()

set(faults "")
file(GLOB_RECURSE files RELATIVE "${SRC}" "${SRC}/*.h" "${SRC}/*.cpp")
list(SORT files)

# A check that finds no file to read would pass on nothing, so it fails
# instead, whether the folder is missing or holds no source file
if(NOT files)
    set(why "isn't a folder")
    if(IS_DIRECTORY "${SRC}")
        set(why "holds no .h or .cpp file")
    endif()
    message(FATAL_ERROR "There's nothing to check: ${SRC} ${why}. Name a "
        "folder of the parts, such as src, with -D SRC=<folder>.")
endif()

foreach(file IN LISTS files)
    # A file belongs to the part whose folder it's in
    if(NOT file MATCHES "^([^/]+)/")
        fault("${file}: isn't in a part's folder")
        continue()
    endif()
    set(part "${CMAKE_MATCH_1}")
    if(NOT part IN_LIST parts)
        fault("${file}: ${part} isn't one of the seven parts")
        continue()
    endif()

    # Each #include must stay inside the table
    file(STRINGS "${SRC}/${file}" lines REGEX "^[ \t]*#[ \t]*include")
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "include[ \t]*([<\"])([^>\"]+)[>\"]")
            continue()
        endif()
        set(name "${CMAKE_MATCH_2}")
        if(CMAKE_MATCH_1 STREQUAL "<")
            set(shown "<${name}>")
        else()
            set(shown "\"${name}\"")
        endif()
        set(folder "")
        set(header "${name}")
        if(name MATCHES "^([^/]+)/(.+)$")
            set(folder "${CMAKE_MATCH_1}")
            set(header "${CMAKE_MATCH_2}")
        endif()
        if(folder IN_LIST parts)
            if(folder STREQUAL part)
                # A part may include any of its own files
            elseif(NOT folder IN_LIST uses_${part})
                if(uses_${part})
                    join_words(allowed ${uses_${part}})
                    fault("${file}: includes ${shown}, but "
                        "${part} may use only ${allowed}")
                else()
                    fault("${file}: includes ${shown}, but "
                        "${part} may use no other part")
                endif()
            elseif(NOT folder STREQUAL "base" AND
                   NOT header IN_LIST front_${folder})
                fault("${file}: includes ${shown}, which "
                    "isn't in the front of ${folder}")
            endif()
        elseif(folder STREQUAL "SDL3")
            if(NOT part IN_LIST sdl_parts)
                fault("${file}: includes ${shown}, but only "
                    "app and look may use SDL")
            endif()
        elseif(folder STREQUAL "emscripten" OR name STREQUAL "emscripten.h")
            if(NOT part IN_LIST emscripten_parts)
                fault("${file}: includes ${shown}, but only "
                    "app may use Emscripten")
            endif()
        elseif(shown MATCHES "^\"")
            fault("${file}: includes ${shown}, which doesn't "
                "name a part's folder, as \"rules/run.h\" does")
        elseif(NOT folder STREQUAL "")
            fault("${file}: includes ${shown}, from a library "
                "the parts don't use")
        elseif(part IN_LIST steady_parts AND name IN_LIST unsteady_headers)
            fault("${file}: includes ${shown}, which can make "
                "a run differ between builds")
        endif()
    endforeach()

    if(part IN_LIST steady_parts)
        check_habits("${SRC}/${file}" "${file}")
    endif()
endforeach()

# The bot's files, if a folder of them was named, which must hold some
if(DEFINED BOT)
    file(GLOB bot_files RELATIVE "${BOT}" "${BOT}/*.h" "${BOT}/*.cpp")
    list(SORT bot_files)
    if(NOT bot_files)
        set(why "isn't a folder")
        if(IS_DIRECTORY "${BOT}")
            set(why "holds no .h or .cpp file")
        endif()
        message(FATAL_ERROR "There's no bot to check: ${BOT} ${why}. Name "
            "the bot's folder, such as tools/bot, with -D BOT=<folder>.")
    endif()
    list(LENGTH bot_files bot_count)
endif()
foreach(file IN LISTS bot_files)
    set(shown_file "bot/${file}")
    file(STRINGS "${BOT}/${file}" lines REGEX "^[ \t]*#[ \t]*include")
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "include[ \t]*([<\"])([^>\"]+)[>\"]")
            continue()
        endif()
        set(name "${CMAKE_MATCH_2}")
        if(CMAKE_MATCH_1 STREQUAL "<")
            set(shown "<${name}>")
        else()
            set(shown "\"${name}\"")
        endif()
        set(folder "")
        set(header "${name}")
        if(name MATCHES "^([^/]+)/(.+)$")
            set(folder "${CMAKE_MATCH_1}")
            set(header "${CMAKE_MATCH_2}")
        endif()
        # A header of the game's own, or of a library, by its folder or by
        # quotes, whichever marks it was written between, since the
        # compiler finds either way; only a standard header is neither
        set(own FALSE)
        if(shown MATCHES "^\"" OR NOT folder STREQUAL "")
            set(own TRUE)
        endif()
        if(name IN_LIST unsteady_headers)
            fault("${shown_file}: includes ${shown}, which can make "
                "the bot differ between builds")
        elseif(name STREQUAL "base/rng.h" AND
               (file IN_LIST bot_rules OR file IN_LIST bot_sight))
            fault("${shown_file}: includes ${shown}, but the bot has "
                "no chance of its own")
        elseif(file IN_LIST bot_sight AND NOT folder STREQUAL "base" AND
               own)
            fault("${shown_file}: includes ${shown}, but what the bot "
                "sees may hold only base's and the standard library's")
        elseif(file IN_LIST bot_rules AND NOT folder STREQUAL "base" AND
               own AND NOT name IN_LIST bot_rules_see)
            fault("${shown_file}: includes ${shown}, but the bot's rules "
                "may see only bot/sight.h, flow/commands.h and base")
        elseif(folder STREQUAL "bot" OR folder STREQUAL "base")
            # The bot may include its own files, and any of base's
        elseif(folder IN_LIST bot_uses)
            if(NOT header IN_LIST front_${folder})
                fault("${shown_file}: includes ${shown}, which "
                    "isn't in the front of ${folder}")
            endif()
        elseif(folder IN_LIST parts)
            join_words(allowed ${bot_uses})
            fault("${shown_file}: includes ${shown}, but the bot may "
                "use only ${allowed}")
        elseif(shown MATCHES "^\"" OR NOT folder STREQUAL "")
            fault("${shown_file}: includes ${shown}, which isn't the "
                "bot's or a part's it may use")
        endif()
    endforeach()
    check_habits("${BOT}/${file}" "${shown_file}")
endforeach()
list(REMOVE_DUPLICATES faults)

if(DEFINED EXPECT)
    file(STRINGS "${EXPECT}" expected)
    list(TRANSFORM expected REPLACE "\r$" "")
    list(SORT faults)
    list(SORT expected)
    if(NOT faults STREQUAL expected)
        list(JOIN faults "\n  " found)
        list(JOIN expected "\n  " wanted)
        message(FATAL_ERROR "The check found:\n  ${found}\n"
            "but it should have found:\n  ${wanted}")
    endif()
    list(LENGTH expected count)
    message(STATUS "The check found all ${count} faults it should, and "
        "no others")
elseif(faults)
    list(LENGTH faults count)
    list(JOIN faults "\n  " found)
    set(noun "faults")
    if(count EQUAL 1)
        set(noun "fault")
    endif()
    message(FATAL_ERROR "${count} ${noun} in the borders and habits:\n"
        "  ${found}\n"
        "The parts table is in docs/ARCHITECTURE.md, and base's own sine, "
        "cosine, arctangent and exponential are in src/base/steady.h.")
else()
    list(LENGTH files count)
    if(DEFINED bot_count)
        math(EXPR count "${count} + ${bot_count}")
    endif()
    message(STATUS "The borders and habits hold in all ${count} files")
endif()
