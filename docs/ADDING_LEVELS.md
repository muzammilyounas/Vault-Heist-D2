# Levels (D2)

Levels are JSON in `levels/act1..5.json`: `{act, actTitle, levels:[{id, title, concept, mission, type, graph:{vertices:[{label,x,y}], edges:[{from,to,weight,capacity,directed}]}, ...}]}`.
Coordinates are in a 1000 x 600 space. `type` selects the Level class (see `createLevel` in `src/game/Level.cpp`); multi-round levels (2.2, 4.1, 4.2) use a `rounds` array.
Optimal answers are always computed by the algorithms, never typed. Adding a level of an existing type needs no recompilation; update the expected level count in `tests/test_game.cpp`.

Story text (intro, act cutscenes, briefings, win quips, notebook pages, finale, credits) lives in `levels/story.json`; every mission id needs an entry in `missions`
and every act an entry in `acts` (3 cutscene lines). `tests` check this (`StoryManager::check`).
