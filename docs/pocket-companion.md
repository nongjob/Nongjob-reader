# Pocket Companion
Open Settings > General > Pocket Companion (both home layouts).
Calendar: left/right changes month; Confirm toggles Buddhist/Gregorian year.
Weather: reads existing sleep dashboard cache, up to seven days. Select city
from presets to replace /weather.json, or use custom coordinates in that file.
Connect Wi-Fi and enter sleep with battery/heap sufficient for existing refresh.
No live network call in menu. Existing 3-day cache shows 3 days until refreshed.
Reading time: today and last 7 days, limited to recent 64 KiB of the existing
session log; flagged when truncated. Not a full history or streak calculator.
OX: move selection and Confirm to play X; computer replies. Confirm after a
result starts new board. Blackjack: Confirm hit, right stand, no money or bets.
Sudoku: move selection, Confirm cycles editable digit (0 clears); one base
puzzle with digit permutations. Fixed cells have underline. Win counters saved
in /.crosspoint/pocket-scores.json. Version 1 of the same score file also saves game state after moves/new games.
Invalid saved states are ignored; cursor position is not persisted. Game data
is not written merely for navigation. No guarantee against SD corruption.
No background timers, new network wakeups, or large resident cache.
