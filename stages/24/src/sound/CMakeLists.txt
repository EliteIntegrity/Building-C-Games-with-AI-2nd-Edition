# From Chapter 20, the sound part, sound: what the screens tell to play, a
# Sound, Sound.h, as they tell a Canvas what to draw; every cue, named as its
# file is, Cues.h; and how each place's music and ambience follow the
# Light, Mood.h. All three are shared headers, and so is MixerSound.h, the
# real sound, which plays through SDL3_mixer, and which the tests play into
# memory. None of them holds anything from SDL, so the tests may include
# them. MixerParts.h is the sound part's own: the real sound's pieces, which
# hold SDL3_mixer's types, and from Chapter 24, in MixerFiles.cpp, reach
# their files through the platform's assets.
#
# SDL3_mixer is built here, from its source in third_party, as a static
# library linked into the sound part, with only the two decoders the game's
# files need: WAV, for the cues, and Ogg Vorbis, through stb_vorbis, which
# is in its source, for the loops and the music. Everything else it can
# decode is left out, and so are its tests, its examples and its install.
# It's other people's code, so it keeps its own warning level, /W2, rather
# than our /W4 /WX, which the top CMakeLists.txt gives every folder
set(BUILD_SHARED_LIBS OFF)
foreach(left_out
        SDLMIXER_INSTALL SDLMIXER_TESTS SDLMIXER_EXAMPLES SDLMIXER_VENDORED
        SDLMIXER_DEPS_SHARED SDLMIXER_AIFF SDLMIXER_VOC SDLMIXER_AU
        SDLMIXER_FLAC SDLMIXER_GME SDLMIXER_MOD SDLMIXER_MP3 SDLMIXER_MIDI
        SDLMIXER_OPUS SDLMIXER_VORBIS_VORBISFILE SDLMIXER_VORBIS_TREMOR
        SDLMIXER_WAVPACK)
    set(${left_out} OFF)
endforeach()
set(SDLMIXER_WAVE ON)
set(SDLMIXER_VORBIS_STB ON)
add_subdirectory("${PROJECT_SOURCE_DIR}/third_party/SDL3_mixer"
    "${CMAKE_BINARY_DIR}/third_party/SDL3_mixer" EXCLUDE_FROM_ALL)
get_target_property(mixer_options SDL3_mixer-static COMPILE_OPTIONS)
list(REMOVE_ITEM mixer_options /W4 /WX)

# From Chapter 24, the browser's build makes every warning an error with
# -Werror, which SDL3_mixer is left out of in the same way
if(EMSCRIPTEN)
    list(REMOVE_ITEM mixer_options -Werror)
endif()
set_target_properties(SDL3_mixer-static PROPERTIES
    COMPILE_OPTIONS "${mixer_options}")

add_library(sound STATIC
    Cues.h
    Mood.h
    Mood.cpp
    Sound.h
    MixerSound.h
    MixerSound.cpp
    MixerParts.h
    MixerParts.cpp
    MixerFiles.cpp)
target_include_directories(sound PUBLIC "${PROJECT_SOURCE_DIR}/src")

# The sound part plays through SDL3_mixer, which uses SDL, so whatever links
# it needs SDL3.dll beside it, as the game and the tests have. From Chapter
# 24, it reaches its files through the platform's assets, platform/Assets.h
target_link_libraries(sound
    PUBLIC SDL3::SDL3
    PRIVATE SDL3_mixer::SDL3_mixer platform)
