cmake_minimum_required(VERSION 3.16)
project(VaultHeist CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
  add_compile_options(/W3 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wno-missing-field-initializers)
endif()

# ---------------------------------------------------------------------------
# Model + game logic: pure C++17, no SFML. Shared by the game, tests, bench.
# ---------------------------------------------------------------------------
add_library(vault_model STATIC
  src/model/EventLog.cpp src/model/Serializer.cpp src/model/BinaryTree.cpp
  src/model/BST.cpp src/model/AVLTree.cpp src/model/MaxHeap.cpp src/model/Validator.cpp)

add_library(vault_game STATIC
  src/game/Json.cpp src/game/ScoreSystem.cpp src/game/Level.cpp
  src/game/Act1Levels.cpp src/game/Act2Levels.cpp src/game/Act3Levels.cpp src/game/Act4Levels.cpp
  src/game/LevelManager.cpp src/game/SaveManager.cpp)
target_link_libraries(vault_game PUBLIC vault_model)

# ---------------------------------------------------------------------------
# Unit tests (no GUI) and benchmarks (no GUI, no event recording)
# ---------------------------------------------------------------------------
add_executable(vault_tests tests/test_main.cpp tests/test_model.cpp tests/test_game.cpp)
target_link_libraries(vault_tests PRIVATE vault_game)
target_compile_definitions(vault_tests PRIVATE VH_LEVEL_DIR="${CMAKE_SOURCE_DIR}/levels")

add_executable(vault_bench bench/benchmark.cpp)
target_link_libraries(vault_bench PRIVATE vault_model)

enable_testing()
add_test(NAME unit_tests COMMAND vault_tests)

# ---------------------------------------------------------------------------
# The game (needs SFML 2.5 / 2.6)
# ---------------------------------------------------------------------------
find_package(SFML 2.5 COMPONENTS graphics window system QUIET)
find_package(SFML 2.5 COMPONENTS audio QUIET)   # optional: sound
if(SFML_FOUND)
  add_executable(VaultHeist
    src/main.cpp src/gui/App.cpp src/gui/Widgets.cpp src/gui/LayoutEngine.cpp
    src/gui/AnimationController.cpp src/gui/Renderer.cpp src/gui/LevelScreen.cpp
    src/gui/Screens.cpp src/gui/SandboxScreen.cpp src/gui/Cartoon.cpp src/gui/Dungeon.cpp src/gui/UiKit.cpp src/gui/Characters.cpp src/gui/MapTiles.cpp src/gui/Scenes.cpp src/gui/TitleLogo.cpp src/gui/Typography.cpp src/gui/TypographyScreen.cpp src/gui/IntroScreen.cpp src/gui/LogoPreviewScreen.cpp src/gui/LogoArt.cpp src/gui/AutoPlayer.cpp src/gui/ReportScreen.cpp src/gui/Patrol.cpp src/gui/Building.cpp src/gui/PatrolPreviewScreen.cpp src/gui/Sound.cpp)
  target_link_libraries(VaultHeist PRIVATE vault_game sfml-graphics sfml-window sfml-system)
  if(SFML_AUDIO_FOUND OR TARGET sfml-audio)
    target_link_libraries(VaultHeist PRIVATE sfml-audio)
    target_compile_definitions(VaultHeist PRIVATE VH_AUDIO)
  endif()
  if(NOT MSVC)
    # SFML 2.6's own headers use std::basic_string<Uint32>, which newer libc++ flags as deprecated
    target_compile_options(VaultHeist PRIVATE -Wno-deprecated-declarations)
  endif()
  # copy fonts and level files next to the executable
  add_custom_command(TARGET VaultHeist POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:VaultHeist>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/levels $<TARGET_FILE_DIR:VaultHeist>/levels)
else()
  message(WARNING "SFML 2.5+ not found: building tests and benchmarks only. "
                  "Set SFML_DIR to <SFML>/lib/cmake/SFML to build the game.")
endif()
