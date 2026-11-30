# Our own tests of the screens, in tests.exe: of the words every screen
# shares, and of each screen, drawn on the recording canvas, in
# contracts/RecordingCanvas.h, with no window, checking what it drew, and
# where. Those of the shared words and the debug screens are here, and the
# run's screens' and the card table's are in run/ and table/, each listed in
# its own folder's CMakeLists.txt, so the builders of the two never touch
# the same files
target_sources(tests PRIVATE
    CancelTests.cpp
    DeviceTests.cpp
    EnemyNameTests.cpp
    EventCueTests.cpp
    FightScreenTests.cpp
    ProblemListTests.cpp
    ScreenSoundTests.cpp)

add_subdirectory(run)
add_subdirectory(table)
