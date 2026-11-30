#!/bin/sh
# Chapter 29's look check: puts every picture of main beside its references,
# into the report's folder. Run from the check's temp folder.
set -e
O="C:/LCPPBBG/WITH AI/evidence/wickstand/ch29/look-check"
P="C:/LCPPBBG/WITH AI/wickstand/build/shots"
C="C:/LCPPBBG/WITH AI/evidence/wickstand/ch21/shots"
E="C:/LCPPBBG/WITH AI/evidence/wickstand/ch28/shots"
S=shots/seven
J=shots/john
A=shots/arcs
W=shots/web
rm -f "$O"/*.png
pair() { python pair.py "$@"; }

pair "$O/01_title.png" 720 "$P/1-title.png" "Prototype (d49a7af)" "$C/title.png" "Chapter 21 (cbdfd37)" "$S/title.png" "main now (6bd3ee3)"
pair "$O/02_start.png" 720 "$P/2-first-seconds.png" "Prototype, 0:05" "$C/start.png" "Chapter 21, seed 7, 0:02" "$S/start.png" "main now, seed 7, 0:02" "$J/start.png" "main now, John's run, 0:05"
pair "$O/03_first_ring.png" 720 "$P/3-every-side.png" "Prototype, the first ring, 2:31, level 9" "$J/ring_1.png" "main now, John's run, the first ring, 2:31, level 9"
pair "$O/04_ring_skip.png" 720 "$C/busy_ring.png" "Chapter 21, seed 7, dev skip, 2:31" "$S/busy_ring.png" "main now, seed 7, dev skip, 2:31"
pair "$O/05_rush.png" 720 "$C/busy_rush.png" "Chapter 21, seed 7, 2:33" "$S/busy_rush.png" "main now, seed 7, 2:33"
pair "$O/06_busy_later.png" 720 "$C/busy_later.png" "Chapter 21, seed 7, 2:39" "$S/busy_later.png" "main now, seed 7, 2:39"
pair "$O/07_busy_after.png" 720 "$C/busy_after.png" "Chapter 21, seed 7, 2:53" "$S/busy_after.png" "main now, seed 7, 2:53"
pair "$O/08_five_minutes.png" 720 "$P/5-five-minutes.png" "Prototype, 5:30, level 16" "$J/ring_2.png" "main now, John's run, the second ring, 5:02" "$J/five_minutes.png" "main now, John's run, 5:30, level 15"
pair "$O/09_tell.png" 720 "$E/wide_swing-0.png" "Chapter 28, a bot run, 3:13" "$J/tell_a.png" "main now, John's run, 4:36" "$J/tell_b.png" "main now, John's run, 6:50"
pair "$O/10_tell_zoom.png" 400 "$E/zoom-tell.png" "Chapter 28" "$E/zoom-tell2.png" "Chapter 28" crops/tell_a_zoom.png "main now, John's run, 4:36" crops/wide_tell_zoom.png "main now, bot, seed 1, 2:05"
pair "$O/11_arc_wide_swing.png" 720 "$E/wide_swing-0.png" "Chapter 28, Wide Swing, 3:13" "$A/wide_swing-0.png" "main now, Wide Swing, bot, seed 1"
pair "$O/12_arc_backswing.png" 720 "$E/backswing-0.png" "Chapter 28, Backswing, 3:47" "$A/backswing-0.png" "main now, Backswing, bot, seed 5"
pair "$O/13_arc_long_haft.png" 720 "$E/long_haft-0.png" "Chapter 28, Long Haft, 2:18" "$A/long_haft-0.png" "main now, Long Haft, bot, seed 4"
pair "$O/14_cards_first.png" 720 "$P/4-level-up.png" "Prototype, level 2, 0:12" "$C/cards.png" "Chapter 21, seed 7, level 2" "$S/cards.png" "main now, seed 7, level 2" "$J/first_cards.png" "main now, John's run, level 2"
pair "$O/15_cards_later.png" 720 "$C/cards.png" "Chapter 21, level 2" "$J/mid_cards.png" "main now, John's run, level 13, 4:04" "$J/late_cards.png" "main now, John's run, the 20th offer"
pair "$O/16_last_minute.png" 720 "$P/6-last-minute.png" "Prototype, 9:01, level 24" "$J/last_minute.png" "main now, John's run, 9:01" "$J/near_end.png" "main now, John's run, 9:50"
pair "$O/17_falling.png" 720 "$C/falling.png" "Chapter 21, seed 7, 1 s after the fall" "$S/falling.png" "main now, seed 7, 1 s after the fall"
pair "$O/18_end_fell.png" 720 "$P/8-fell.png" "Prototype, fell at 1:35" "$C/end.png" "Chapter 21, seed 7, fell at 2:53" "$S/end.png" "main now, seed 7, fell at 2:53"
pair "$O/19_end_won.png" 720 "$P/7-survived.png" "Prototype, a win" "$J/won_banner.png" "main now, John's win, 0.6 s after 10:00" "$J/won_end.png" "main now, John's win, 2 s after"
pair "$O/20_web_title.png" 720 "$S/title.png" "Windows, 1280 x 720" "$W/web_title.png" "Web, a phone held sideways, 844 x 390 at 3x"
pair "$O/21_web_start.png" 720 "$S/start.png" "Windows, seed 7, 0:02" "$W/web_start.png" "Web, its own seed, 0:03"
pair "$O/22_web_ring.png" 720 "$S/busy_ring.png" "Windows, seed 7, dev skip, 2:31" "$W/web_ring.png" "Web, dev skip, 2:31"
pair "$O/23_web_cards.png" 720 "$S/cards.png" "Windows, seed 7, level 2" "$W/web_busy.png" "Web, level 2, 2:37"
echo pairs made
