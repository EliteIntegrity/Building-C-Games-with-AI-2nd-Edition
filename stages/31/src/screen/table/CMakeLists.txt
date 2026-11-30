# The card table, from Chapter 17, in the namespace screen::table: the
# fight as the player sees it, with the lamplight, which takes the place of
# the debug screen's fight in ../debug, behind FightScreen.h. Each of its
# pieces draws only through a Canvas, as every screen does, and its tests
# go in tests/screen/table. This folder is the table builder's, and the
# run's screens, in ../run, are another builder's, so this folder's files
# are listed here, and only here. Every timing it plays out is in
# Timings.h. Every color is in ../Palette.h, which every screen shares
target_sources(screen PRIVATE
    Blows.h
    BlowKinds.cpp
    BlowShapes.cpp
    CardTable.h
    CardTable.cpp
    CardTableInput.cpp
    Cards.h
    Cards.cpp
    CreatureSizes.h
    CreatureSizes.cpp
    Icons.h
    Icons.cpp
    PileView.cpp
    Playback.h
    Playback.cpp
    Shown.h
    Shown.cpp
    TableAmbience.h
    TableAmbience.cpp
    TableAmbienceDraw.cpp
    TableBlows.cpp
    TableBubble.h
    TableBubble.cpp
    TableDraw.h
    TableEffects.cpp
    TableEnemies.cpp
    TableFan.cpp
    TableFigures.cpp
    TableHelp.cpp
    TableHero.cpp
    TableLamp.h
    TableLamp.cpp
    TableLayout.h
    TableLayout.cpp
    TablePiles.cpp
    Timings.h
    Tips.h
    Tips.cpp)
