# The game, Wickdown.exe. For now it's a fight against a Pale Crawler, shown
# in SDL's debug text, and a new one with a new seed once it's over. WIN32
# makes a windowed program, so no console window opens beside it.
add_executable(Wickdown WIN32
    main.cpp
    DebugDraw.h
    DebugDraw.cpp
    DebugFight.h
    DebugFight.cpp
    EventText.h
    EventText.cpp)
target_link_libraries(Wickdown PRIVATE rules platform SDL3::SDL3)

# Copy SDL3.dll next to the program after each build, so it runs from
# Visual Studio and the terminal.
add_custom_command(TARGET Wickdown POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:Wickdown>"
    VERBATIM)
