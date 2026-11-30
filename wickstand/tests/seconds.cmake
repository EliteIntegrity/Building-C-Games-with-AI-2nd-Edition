# What a replay tool prints for a record a second at a time, and how the
# checks that read it tell that it's whole: a line for each whole second
# of the record's steps, each at its own step, and a last line for its end,
# at its last step. The check of the replay tool, tests/replay.cmake, and
# the check of the same run, tests/same_run.cmake, include it, so that a
# replay tool that printed nothing, or too little, or something else, can
# pass neither, even where two tools print the same wrong lines.
#
# The comment at the top of tools/replay.cpp says what each line holds.

# How many steps the rules take for each second of a run, as kStepsPerSecond
# in src/rules/run.h says
set(steps_per_second 120)

# A fingerprint, written as 16 small hexadecimal digits, and a time, such
# as 2:30, or 2:30.42 on the run's clock
string(REPEAT "[0-9a-f]" 16 hex16)
set(time "[0-9]+:[0-5][0-9]")

# Returns how many steps a record holds, adding up its rows of steps
function(steps_in path out)
    file(STRINGS "${path}" rows REGEX "^step ")
    set(steps 0)
    foreach(row IN LISTS rows)
        if(row MATCHES "([0-9]+)[ \t\r]*$")
            math(EXPR steps "${steps} + ${CMAKE_MATCH_1}")
        endif()
    endforeach()
    set(${out} "${steps}" PARENT_SCOPE)
endfunction()

# Sets a variable to what's wrong with the lines a replay tool, named as
# who, printed for a record a second at a time, as a fault's words after
# the record's name, or to nothing if they're whole. Sets another to the
# fingerprint their last line, for the record's end, gives, once they are
function(seconds_fault record lines who fault_out end_out)
    set(fault "")
    set(ending "")
    set(last "")
    if(lines)
        list(POP_BACK lines last)
    endif()
    steps_in("${record}" steps)
    math(EXPR whole "${steps} / ${steps_per_second}")
    list(LENGTH lines count)
    set(end "^end step ${steps} clock ${time}\\.[0-9][0-9] (${hex16})$")
    if(NOT count EQUAL whole)
        string(CONCAT fault "its ${steps} steps make ${whole} whole "
            "seconds, but ${who} printed ${count} lines for them")
    else()
        set(second 0)
        foreach(line IN LISTS lines)
            math(EXPR second "${second} + 1")
            math(EXPR at "${second} * ${steps_per_second}")
            set(wanted
                "^${time} step ${at} clock ${time}\\.[0-9][0-9] ${hex16}$")
            if(NOT line MATCHES "${wanted}")
                string(CONCAT fault "${who}'s line for second ${second} "
                    "isn't for step ${at}")
                break()
            endif()
        endforeach()
        if(fault STREQUAL "" AND last MATCHES "${end}")
            set(ending "${CMAKE_MATCH_1}")
        elseif(fault STREQUAL "")
            string(CONCAT fault "${who}'s last line isn't the end of its "
                "${steps} steps")
        endif()
    endif()
    set(${fault_out} "${fault}" PARENT_SCOPE)
    set(${end_out} "${ending}" PARENT_SCOPE)
endfunction()
