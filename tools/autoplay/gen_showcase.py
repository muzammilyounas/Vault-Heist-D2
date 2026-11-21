#!/usr/bin/env python3
"""Writes the ~5 minute SHOWCASE script (and a preloaded save) for `VaultHeist --autoplay` (DEV-ONLY).
usage: gen_showcase.py WORKDIR [MODE]      MODE live (default, 60 fps) | fast (check only)
The run starts with the intro (never skipped), shows the menu, cheat list, campaign, Sandbox, Endless, shop, report and the cheat codes at work,
with a visible human-like mouse cursor. A preloaded save gives the map some stars and gems so the shop can be used."""
import sys
work = sys.argv[1]; mode = sys.argv[2] if len(sys.argv) > 2 else "live"
idle = int(sys.argv[3]) if len(sys.argv) > 3 else 0        # seconds the game window just waits first (time to select it in OBS and press Record)
shots = work + "/shots"
# The showcase starts from a FRESH save: only level 1.1 is open, everything else is locked until the OPENALL cheat is typed on the map.
save = "VAULTHEIST_SAVE 1\nsetting speed 1\n"
open(work + "/savegame.txt", "w").write(save)

L = [mode, "cursor on", "autoshots -"]
if idle > 0: L.append("wait %d" % (idle * 60))
L.append("mark START")
def A(*a): L.extend(a)
# 1. main menu: the cursor tours the buttons
A("wait 60", "hover 680 416", "wait 20", "hover 680 470", "wait 20", "hover 680 524", "wait 20", "hover 1090 440", "wait 25", "hover 1090 620", "wait 40", "hover 680 416", "wait 20", "shot %s/sc_menu.png" % shots, "mark MENU")
# 2. the cheat-code list (F1)
A("key F1", "wait 150", "mark CHEATLIST", "wait 150", "key F1", "wait 40")
# 3. CAMPAIGN: the story intro plays in full, then the map
A("intro", "click 680 416", "waitscreen Intro 400", "waitscreen Map 3000", "mark MAP", "wait 60",
  "hover 190 175", "wait 25", "hover 515 300", "wait 25", "hover 840 427", "wait 25", "hover 1165 175", "wait 40")
# 3a. level 1.1 (a few moves, with wrong ones: the alarm and the patrollers react). The other levels are still locked on the map.
A("click 190 175", "wait 110", "click 885 538", "waitscreen Level 400", "wait 40", "shot %s/sc_level11.png" % shots, "autolevel 3 0 0 16 31", "mark LEVEL11",
  "key Escape", "waitscreen Map 400", "wait 60", "shot %s/sc_locked.png" % shots)
# 3b. the OPENALL cheat unlocks every level (typed on the map)
A("typekeys OPENALL", "wait 200", "mark OPENALL")
# 3c. level 1.5 is lost on purpose (busted), then retried and won perfectly (3 stars = gems for the shop)
A("click 190 679", "wait 90", "click 885 538", "waitscreen Level 400", "wait 30",
  "autolevel 6 0 1 6", "waitscreen Result 2400", "wait 360", "shot %s/sc_busted.png" % shots, "mark BUSTED", "click 680 689", "waitscreen Level 400", "wait 40", "autolevel 0 0 0 14", "waitscreen Result 2400", "wait 150",
  "click 505 721", "waitscreen Map 400", "wait 30")
# 3d. level 3.2: AVL rotations, played perfectly (3 stars)
A("click 840 300", "wait 90", "click 885 538", "waitscreen Level 400", "wait 40", "autolevel 0 0 0 16", "waitscreen Result 2400", "wait 200", "mark LEVEL32",
  "click 505 721", "waitscreen Map 400", "wait 40")
# 3e. level 4.1 (Max Heap) with the four in-level cheat codes working
A("click 1165 175", "wait 80", "click 885 538", "waitscreen Level 400", "wait 40",
  "typekeys TREASUREEYE", "wait 200", "typekeys GHOSTMODE", "wait 170", "typekeys TIMEFREEZE", "wait 230", "typekeys MASTERKEY", "wait 150", "shot %s/sc_cheats.png" % shots,
  "autolevel 1 0 0 14", "waitscreen Result 2400", "wait 130", "mark CHEATS", "click 505 721", "waitscreen Map 400", "wait 40")
# 3f. back to the main menu
A("key Escape", "waitscreen Menu 400", "wait 40")
# 4. ENDLESS survival (it collapses by itself: the game-over screen is part of the show; then "Main menu")
A("click 680 470", "waitscreen Level 300", "wait 780", "wait 170", "mark ENDLESS", "click 957 688", "waitscreen Menu 300", "wait 40")
# 5. SANDBOX: BST, AVL rotations, many nodes + zoom/fit, heap sort
A("click 680 524", "wait 50",
  "click 1094 57", "wait 20", "click 1109 296", "wait 20", "click 1155 121", "type 50,30,70,20,40,60,80", "wait 10", "click 1010 182", "wait 230",
  "click 1155 121", "type 65", "click 1182 182", "wait 200",
  "click 1161 57", "wait 20", "click 1236 296", "wait 15", "click 1155 121", "type 10,20,30,40,50,25", "wait 10", "click 1010 182", "wait 330",
  "click 1236 296", "wait 15", "click 1155 121", "type 40", "click 1141 296", "wait 120", "move 480 300", "wheel 480 300 -1", "wheel 480 300 -1", "wait 40",
  "wheel 480 300 1", "wheel 480 300 1", "wait 30", "key F", "wait 70",
  "click 1253 57", "wait 50", "click 1020 258", "wait 80", "click 1050 220", "wait 260", "click 1280 220", "wait 620", "mark SANDBOX",
  "key Escape", "waitscreen Menu 400", "wait 30")
# 6. gem shop: hover animations, buy, equip
A("hover 1090 620", "waitscreen Menu 40", "click 1090 620", "waitscreen Shop 400", "wait 60", "hover 250 300", "wait 40", "hover 680 300", "wait 50", "hover 1110 300", "wait 40",
  "click 680 637", "wait 100", "click 755 504", "wait 80", "shot %s/sc_shop.png" % shots, "click 1110 637", "wait 100", "click 1160 504", "wait 100", "mark SHOP", "key Escape", "waitscreen Menu 400", "wait 30")
# 7. benchmark report, then the menu again to finish
A("click 680 632", "wait 50", "click 680 412", "wait 420", "key Right", "wait 100", "mark REPORT", "key Escape", "waitscreen Menu 400", "wait 600", "mark END", "quit")
open(work + "/scripts/showcase.txt", "w").write("\n".join(L) + "\n")
print("showcase.txt written")
