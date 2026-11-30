# The tests of the card table, in src/screen/table, from Chapter 17, in
# tests.exe. This folder is the table builder's, so its files are listed
# here, and only here
target_sources(tests PRIVATE
    AmbienceBlowTests.cpp
    AmbienceHelpers.h
    AmbienceTests.cpp
    CardTableTests.cpp
    EndBoxTests.cpp
    EnemyPanelTests.cpp
    FanHelpers.h
    HandAimTests.cpp
    HandFanTests.cpp
    HandPointerTests.cpp
    LampTests.cpp
    NextMoveTests.cpp
    PlaybackTests.cpp
    SeamHelpers.h
    SeamLayoutTests.cpp
    SeamTests.cpp
    SupplyTableTests.cpp
    TablePictureTests.cpp
    TableRestTests.cpp
    TableSoundTests.cpp)
