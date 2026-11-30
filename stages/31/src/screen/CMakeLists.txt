# The screen part: every screen the game shows, each of which draws only
# through the canvas in draw/Canvas.h, never with SDL itself, so a test can
# hand it the recording canvas. Its folders keep apart what different
# builders work on, each with a namespace of its own, so they never touch
# the same files or clash over a name:
#
#     draw/    screen::draw    the drawing layer, its own library
#     debug/   screen::debug   the debug screens: the choice of fight, the
#                              fight, its log, the dev screen and the list
#                              of problems
#     run/     screen::run     the run's screens, from Chapter 16
#     table/   screen::table   the card table, from Chapter 17
#
# What every screen shares is here at the top, in the namespace screen: the
# words for a fight, which name its enemies, its events and the parts of
# its numbers, and from Chapter 21, every picture the game draws, in
# Pictures.h, a shared header, and from playtest 4, how a button looks, in
# Buttons.h, and from Chapter 23, the device and the pointer, in Device.h,
# a shared header. Each folder below lists its own files, with
# target_sources(screen PRIVATE ...) in its own CMakeLists.txt, so a builder
# adds files to the part without touching this list.
add_subdirectory(draw)

add_library(screen STATIC
    Audible.h
    Audible.cpp
    Buttons.h
    Buttons.cpp
    Device.h
    Device.cpp
    EventCue.h
    EventCue.cpp
    EventText.h
    EventText.cpp
    LogText.h
    LogText.cpp
    Pace.h
    Palette.h
    PartText.h
    PartText.cpp
    Pictures.h
    Pictures.cpp)
target_include_directories(screen PUBLIC "${PROJECT_SOURCE_DIR}/src")

# The screens use the rules' shared headers, whose functions are in the
# rules library, and they handle SDL's events. They draw through Canvas.h,
# which is only a header, so they link nothing of the drawing layer: the
# game hands them the real canvas, and the tests the recording one. From
# Chapter 20, they play through Sound.h in the same way, and link the sound
# part for the mood, moodAt(), which they work out for the places they show.
# From Chapter 28, the words they say that the runner's show says too, and
# the Field Journal, are in the words part, which they link. From Part 6's
# review, the run's last save as the game closes, in run/LastSave.h, waits
# for the platform's saves, so they link the platform too
target_link_libraries(screen PUBLIC rules words sound platform SDL3::SDL3)

add_subdirectory(debug)
add_subdirectory(run)
add_subdirectory(table)
