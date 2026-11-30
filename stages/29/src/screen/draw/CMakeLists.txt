# The drawing layer, screen/draw: the canvas that every screen draws
# through, Canvas.h, which is a shared header, and behind it the real
# canvas, which draws with SDL, and text with SDL_ttf in Roboto Mono. It
# also has the app that draws its frames on the real canvas, which the
# game's apps are, so that only this layer, and the platform's window,
# draw with SDL.
add_library(screen_draw STATIC
    Canvas.h
    CanvasApp.h
    CanvasApp.cpp
    Fonts.h
    Fonts.cpp
    Lamplight.h
    Lamplight.cpp
    SdlCanvas.h
    SdlCanvas.cpp
    SdlLight.cpp
    SdlPictures.cpp
    SdlShapes.cpp
    SdlTurn.cpp
    TextWrap.h
    TextWrap.cpp)
target_include_directories(screen_draw PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(screen_draw
    PUBLIC platform SDL3_ttf::SDL3_ttf SDL3::SDL3)
