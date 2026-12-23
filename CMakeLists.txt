cmake_minimum_required(VERSION 3.21)
project(martebursdag LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SFML COMPONENTS System Window Graphics Audio CONFIG REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(tmxlite REQUIRED IMPORTED_TARGET tmxlite)
pkg_check_modules(zstd REQUIRED IMPORTED_TARGET libzstd)

add_executable(martebursdag
    src/main.cpp
    src/pokemon/Pokemon.cpp
    src/pokemon/Pokemon_loader.cpp
    src/pokemon/Stats.cpp
    src/pokemon/PokemonFactory.cpp # claude: give pokemon
    src/move/Move.cpp
    src/move/Move_loader.cpp
    src/move/Move_display.cpp
    src/move/Protect.cpp
    src/typechart/TypeChart.cpp
    src/battle/DamageCalc.cpp
    src/battle/StatusDamage.cpp
    src/battle/Simulator.cpp
    src/world/TileMap.cpp
    src/world/GridActor.cpp
    src/world/Camera.cpp # claude: build the Camera source file
    src/scene/SceneStack.cpp
    src/scene/Overworld.cpp
    src/scene/IntroScene.cpp # claude: intro
    src/ui/TextBox.cpp # claude: intro
    src/scene/DialogueScene.cpp # claude: dialogue
    src/world/Dialogue.cpp # claude: npc dialogue
    src/game/GameFlags.cpp # claude: game flags
    src/game/Party.cpp # claude: party
    src/game/Inventory.cpp # claude: inventory
    src/ui/YesNoBox.cpp # claude: yes no box
    src/ui/PokemonPreview.cpp # claude: pokemon preview
    src/scene/NamingScene.cpp # claude: naming
    src/world/Script.cpp # claude: scripts
    src/world/Encounters.cpp # claude: encounters
    src/world/Trainers.cpp # claude: trainers
    src/battlescene/BattleScene.cpp # claude: battle scene
    src/battlescene/BattleTransition.cpp # claude: battle transition
    src/pokemon/Species.cpp # claude: species data
    src/pokemon/Learnset.cpp # claude: learnsets
    src/pokemon/Evolution.cpp # claude: evolutions
    src/pokemon/Leveling.cpp # claude: exp
    src/scene/EvolutionScene.cpp # claude: evolutions
    src/ui/MenuBox.cpp # claude: party screen
    src/scene/PartyScene.cpp # claude: party screen
    src/scene/MartScene.cpp # claude: mart
    src/scene/BagScene.cpp # claude: bag
    src/scene/SummaryScene.cpp # claude: summary
    src/scene/StartMenuScene.cpp # claude: start menu
    src/scene/MoveLearnScene.cpp # claude: forget move
)

target_include_directories(martebursdag PRIVATE include)

target_link_libraries(martebursdag PRIVATE
    SFML::System
    SFML::Window
    SFML::Graphics
    SFML::Audio
    PkgConfig::tmxlite
    PkgConfig::zstd
)
