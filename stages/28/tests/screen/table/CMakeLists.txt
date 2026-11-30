# The tests of the card table, in src/screen/table, from Chapter 17, in
# tests.exe. This folder is the table builder's, so its files are listed
# here, and only here
target_sources(tests PRIVATE
    CardTableTests.cpp
    EnemyPanelTests.cpp
    FanHelpers.h
    HandAimTests.cpp
    HandFanTests.cpp
    HandPointerTests.cpp
    PlaybackTests.cpp
    TablePictureTests.cpp
    TableSoundTests.cpp)
