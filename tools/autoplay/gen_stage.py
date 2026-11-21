#!/usr/bin/env python3
"""Writes an auto-play script for `VaultHeist --autoplay` (DEV-ONLY test aid, not part of the game).
usage: gen_stage.py STAGE MODE WORKDIR [SLOWDOWN]
   STAGE: 0 intro+menu, 1..4 acts, 5 extras (shop, sandbox, report, cheats, endless), or `all` = everything in ONE run, no pauses
   MODE : live (60 fps, watchable) or fast (as fast as possible, for checking)
Level plan per act = (wrong moves, use hint, fail first). A 'fail' level is lost on purpose (busted screen), then retried and won."""
import sys
stage_arg, mode, work = sys.argv[1], sys.argv[2], sys.argv[3]
factor = float(sys.argv[4]) if len(sys.argv) > 4 else 1.0      # every pause and move is this many times slower (live mode only)
shots = work + "/shots"
plans = {1: [(4, 0, 0), (4, 0, 0), (3, 1, 0), (0, 0, 1), (4, 0, 0)],
         2: [(4, 1, 0), (4, 0, 0), (3, 0, 0), (0, 0, 1), (4, 0, 0)],
         3: [(3, 0, 0), (3, 0, 0), (0, 0, 1), (3, 0, 0), (3, 0, 0)],
         4: [(4, 0, 0), (3, 1, 0), (3, 0, 0), (0, 0, 1), (3, 0, 0)]}
xs = {1: 190, 2: 515, 3: 840, 4: 1165}
ys = [175, 300, 427, 553, 679]

def stage_lines(stage):
    """commands of one stage; every stage starts on the main menu and ends back on the main menu"""
    L = []
    def snap(name): L.append("shot %s/%s.png" % (shots, name))
    if stage == 0:                                   # menu, cheat list, settings, then the story intro
        L += ["wait 90"]; snap("s0_menu")
        L += ["intro", "key F1", "wait 330", "key F1", "wait 45", "click 680 632", "wait 100", "click 680 352", "wait 40",
              "click 680 352", "wait 100", "key Escape", "wait 60", "click 680 416", "waitscreen Intro 400", "waitscreen Map 3000", "wait 90", "key Escape", "waitscreen Menu 400", "wait 90"]
    elif stage in plans:
        act = stage
        L += ["wait 90", "click 680 416", "waitscreen Map 400", "wait 90"]
        snap("a%d_map" % act)
        for i, (m, h, f) in enumerate(plans[act]):
            lv = "%d_%d" % (act, i + 1)
            pace = 6 if (act == 2 and i == 4) or (act == 4 and i == 3) else 22        # timed levels need a brisk player; 22 frames (~0.4 s) per move is a quick human
            if i == 0: L += ["click %d %d" % (xs[act], ys[0]), "wait 60"]
            snap("L%s_brief" % lv)
            L += ["wait 70", "click 885 538", "waitscreen Level 400", "wait 40", "autoshots %s/L%s" % (shots, lv)]
            if f:
                L += ["autolevel 8 0 1 %d" % pace, "waitscreen Result 2400", "wait 200"]
                snap("L%s_busted" % lv)
                L += ["wait 150", "click 680 689", "waitscreen Level 400", "wait 90", "autolevel 2 0 0 %d" % pace]
            else:
                L += ["autolevel %d %d 0 %d" % (m, h, pace)]
            L += ["waitscreen Result 2400", "wait 260"]
            snap("L%s_result" % lv)
            L += ["wait 110"]
            if i < 4: L += ["click 680 721", "waitscreen Level 400", "wait 40"]
            else:
                if act == 4:                                         # campaign complete: watch the finale, then the main menu
                    L += ["click 680 721", "waitscreen Finale 400", "wait 600", "screen"]
                    snap("a4_finale")
                    L += ["key Escape", "waitscreen Menu 400", "wait 90", "screen"]
                else:
                    L += ["click 505 721", "waitscreen Map 400", "wait 150", "screen"]    # "Campaign map" button of the result page
                    snap("a%d_done" % act)
                    L += ["wait 180", "key Escape", "waitscreen Menu 400", "wait 90", "screen"]    # map -> main menu
    elif stage == 5:                                 # extras: shop, sandbox, report, cheats, endless
        L += ["wait 90", "click 1090 620", "wait 200"]
        snap("x_shop")
        L += ["move 680 300", "wait 90", "click 680 637", "wait 120", "move 1110 300", "wait 90", "click 1110 637", "wait 150", "click 705 504", "wait 90",
              "click 1060 504", "wait 150"]
        snap("x_shop_bought")
        L += ["key Escape", "wait 90", "click 680 524", "wait 90"]          # sandbox
        L += ["click 1094 57", "wait 40", "click 1109 296", "wait 30", "text 50,30,70,20,40,60,80,10,25,35", "wait 30", "click 1010 182", "wait 700"]
        snap("x_sb_bst")
        L += ["click 1109 296", "wait 30", "text 120", "click 1020 296", "wait 240"]
        snap("x_sb_bst120")
        L += ["move 480 300", "wheel 480 300 -1", "wheel 480 300 -1", "wheel 480 300 -1", "wait 90", "wheel 480 300 1", "wheel 480 300 1", "wheel 480 300 1",
              "wait 90", "key F", "wait 120"]
        L += ["click 1161 57", "wait 40", "click 1236 296", "wait 30", "text 1,2,3,4,5,6,7,8,9,10,11,12", "wait 20", "click 1010 182", "wait 1100"]
        snap("x_sb_avl")
        L += ["click 1253 57", "wait 60", "click 1020 258", "wait 90", "click 1050 220", "wait 600", "click 1280 220", "wait 1200"]
        snap("x_sb_heap")
        L += ["key Escape", "wait 90", "click 680 632", "wait 120", "click 680 412", "wait 700"]      # settings -> report
        snap("x_report1")
        L += ["key Right", "wait 240"]
        snap("x_report2")
        L += ["key Escape", "wait 90", "click 680 416", "wait 120", "click 190 175", "wait 60", "click 885 538", "wait 120",   # cheats inside a level
              "typekeys GHOSTMODE", "wait 240"]
        snap("x_cheat_ghost")
        L += ["autolevel 3 0 0 22 12", "typekeys TIMEFREEZE", "wait 300"]
        snap("x_cheat_freeze")
        L += ["key Escape", "wait 60", "key Escape", "wait 60", "click 680 470", "wait 150", "autolevel 6 0 0 20 160", "wait 200"]  # endless
        snap("x_endless")
        L += ["wait 200"]
    return L

stages = [0, 1, 2, 3, 4, 5] if stage_arg == "all" else [int(stage_arg)]
out = ["live" if mode == "live" else "fast", "autoshots -"]
for st in stages:
    out += stage_lines(st)
out += ["quit"]
final = []
for line in out:                                 # slow everything down by `factor` (timed levels keep their brisk pace so they can still be won)
    t = line.split()
    if t and t[0] == "wait": line = "wait %d" % max(1, int(int(t[1]) * factor))
    elif t and t[0] == "autolevel" and int(t[4]) > 12: t[4] = str(int(int(t[4]) * factor)); line = " ".join(t)
    final.append(line)
name = "all" if stage_arg == "all" else "stage" + stage_arg
open(work + "/scripts/%s.txt" % name, "w").write("\n".join(final) + "\n")
print(name)
