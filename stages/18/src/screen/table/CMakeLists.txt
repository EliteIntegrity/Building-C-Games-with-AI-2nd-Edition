# The card table, from Chapter 17, in the namespace screen::table: the
# fight as the player sees it, with the lamplight, which takes the place of
# the debug screen's fight in ../debug. Each of its screens draws only
# through a Canvas, as every screen does, and its tests go in
# tests/screen/table. This folder is the table builder's, and the run's
# screens, in ../run, are another builder's, so list this folder's files
# here, and only here, as in
#
#     target_sources(screen PRIVATE
#         CardTable.h
#         CardTable.cpp)
#
# It has none yet.
