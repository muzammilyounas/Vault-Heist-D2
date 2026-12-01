Showcase script: an unattended play-through of the whole game for a screen recording (DEV-ONLY, not part of the game).
It drives the REAL window with the dev driver (src/gui/DevScript.*): ONE process and ONE window from the first frame to the Exit click, real time
at 60 fps (the line `fps 60` undoes the driver's default "uncapped" speed). A pointer glides to every click and ripples. Nothing is skipped:
intro, act slides, finale and credits play to their natural end. Missions are played by the perfect player one move at a time.

  bash tools/dev/run_showcase.sh                    about 14 minutes; counts down 10 s first so the recording can be started
  COUNTDOWN=0 bash tools/dev/run_showcase.sh        no countdown
  FPS0=1 bash tools/dev/run_showcase.sh             quick check of the script (about 3 minutes, unthrottled, NOT for recording)

Order: menu tour, How to play, intro comic, map, padlock popup, Act 1 slide, 1.1 (hint, Step, Space, Restart), WELL DONE + new notebook page,
1.2, 2.1 (a deliberate mistake, Restart), 2.2, 3.1, 3.2 (five wrong streets -> BUSTED -> Retry), 4.1, 4.2, 5.1, 5.2, Finale, credits,
Bob's Notebook, Black Market, cheat codes page, story lobby, Run assist, a cheat code in a mission, menu (new outfit), Exit.

While it plays the real mouse and keyboard are ignored; close the window to stop. Keep the OS pointer outside the window.
