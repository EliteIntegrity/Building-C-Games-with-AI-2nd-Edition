# The platform: SDL's main callbacks and the letterboxed window. It's the
# only part that changes for the browser. A program that links it starts in
# MainCallbacks.cpp, which calls makeApp(), and the program defines that.
add_library(platform STATIC
    App.h
    MainCallbacks.cpp
    Window.h
    Window.cpp)
target_include_directories(platform PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(platform PUBLIC SDL3::SDL3)
