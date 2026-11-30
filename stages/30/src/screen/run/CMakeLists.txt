# The run's screens, from Chapter 16, in the namespace screen::run: the map,
# the rewards after a fight, the camp, the trader, the cache, the
# discoveries and the run's end. Each draws only through a Canvas, as every
# screen does, and its tests go in tests/screen/run. This folder is the run
# builder's, and the card table's, in ../table, is another builder's, so
# list this folder's files here, and only here, as in
#
#     target_sources(screen PRIVATE
#         MapScreen.h
#         MapScreen.cpp)

target_sources(screen PRIVATE
    ButtonScreen.h
    ButtonScreen.cpp
    EndScreens.h
    EndScreens.cpp
    Expeditions.h
    Expeditions.cpp
    ExpeditionsScreen.h
    ExpeditionsScreen.cpp
    JournalScreen.h
    JournalScreen.cpp
    LastSave.h
    LastSave.cpp
    MapScreen.h
    MapScreen.cpp
    PlaceScreens.h
    RewardCamp.cpp
    RunDraw.h
    RunDraw.cpp
    RunSound.h
    RunSound.cpp
    SavedRun.h
    SavedRun.cpp
    Settings.h
    Settings.cpp
    SettingsScreen.h
    SettingsScreen.cpp
    TitleScreen.cpp
    TraderDiscovery.cpp
    Volumes.h
    Volumes.cpp)
