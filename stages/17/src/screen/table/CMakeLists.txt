# The card table, from Chapter 17, in the namespace screen::table: the
# fight as the player sees it, with the lamplight, which takes the place of
# the debug screen's fight in ../debug, behind FightScreen.h. Each of its
# pieces draws only through a Canvas, as every screen does, and its tests
# go in tests/screen/table. This folder is the table builder's, and the
# run's screens, in ../run, are another builder's, so this folder's files
# are listed here, and only here. Every timing it plays out is in
# Timings.h, and every color in Palette.h
target_sources(screen PRIVATE
    CardTable.h
    CardTable.cpp
    CardTableInput.cpp
    Cards.h
    Cards.cpp
    Icons.h
    Icons.cpp
    Palette.h
    Playback.h
    Playback.cpp
    Shown.h
    Shown.cpp
    TableDraw.h
    TableEffects.cpp
    TableEnemies.cpp
    TableHero.cpp
    TableLayout.h
    TableLayout.cpp
    Timings.h
    Tips.h
    Tips.cpp)
