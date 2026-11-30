# The tests of the run's screens, in src/screen/run, from Chapter 16, in
# tests.exe. This folder is the run builder's, so list its files here, and
# only here, as in
#
#     target_sources(tests PRIVATE
#         MapScreenTests.cpp)

target_sources(tests PRIVATE
    JournalScreenTests.cpp
    LastSaveTests.cpp
    LookCheckTests.cpp
    MendFaceTests.cpp
    PackScreenTests.cpp
    PaintingSizeTests.cpp
    RunCardTests.cpp
    RunScreenTests.cpp
    RunSoundTests.cpp
    SaveScreenTests.cpp
    SavedRunTests.cpp)
