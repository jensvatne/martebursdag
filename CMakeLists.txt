cmake_minimum_required(VERSION 3.21)
project(martebursdag LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#claude: web port
# MARTE_SFML_SHIM swaps SFML for the SDL2-based stand-in in web/sfml (always on for the Emscripten/web build).
option(MARTE_SFML_SHIM "Use the SDL2 stand-in for SFML (web/sfml)" OFF)
if(EMSCRIPTEN)
    set(MARTE_SFML_SHIM ON)
endif()
if(NOT MARTE_SFML_SHIM)
#claude: web port done
find_package(SFML COMPONENTS System Window Graphics Audio CONFIG REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(tmxlite REQUIRED IMPORTED_TARGET tmxlite)
pkg_check_modules(zstd REQUIRED IMPORTED_TARGET libzstd)
endif() #claude: web port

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
    src/game/PCStorage.cpp # claude: pc
    src/scene/PCScene.cpp # claude: pc
    src/game/SaveGame.cpp # claude: save game
    src/scene/ContinueScene.cpp # claude: save game
    src/game/Items.cpp # claude: medicine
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
    src/scene/DebugMenuScene.cpp # claude: debug menu
    src/scene/CreditsScene.cpp # claude: credits
    src/scene/StartMenuScene.cpp # claude: start menu
    src/scene/MoveLearnScene.cpp # claude: forget move
    src/audio/Music.cpp # claude: music
)

target_include_directories(martebursdag PRIVATE include)

if(NOT MARTE_SFML_SHIM) #claude: web port
target_link_libraries(martebursdag PRIVATE
    SFML::System
    SFML::Window
    SFML::Graphics
    SFML::Audio
    PkgConfig::tmxlite
    PkgConfig::zstd
)
#claude: web port
else()
    # tmxlite from source (it bundles its own zlib/xml code; the maps are CSV, so no zstd)
    include(FetchContent)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    set(TMXLITE_STATIC_LIB TRUE CACHE BOOL "" FORCE)
    FetchContent_Declare(tmxlite
        GIT_REPOSITORY https://github.com/fallahn/tmxlite.git
        GIT_TAG v1.4.5
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR tmxlite)
    FetchContent_MakeAvailable(tmxlite)

    target_sources(martebursdag PRIVATE web/sfml/src/Shim.cpp)
    target_compile_definitions(martebursdag PRIVATE MARTE_SFML_SHIM) # claude: music (the stand-in has no sf::Music)
    target_include_directories(martebursdag BEFORE PRIVATE web/sfml/include web/third_party)
    target_link_libraries(martebursdag PRIVATE tmxlite)

    if(EMSCRIPTEN)
        target_compile_options(martebursdag PRIVATE -sUSE_SDL=2 -sUSE_FREETYPE=1)
        set_target_properties(martebursdag PROPERTIES OUTPUT_NAME "index" SUFFIX ".html")
        target_link_options(martebursdag PRIVATE
            -sUSE_SDL=2 -sUSE_FREETYPE=1
            -sALLOW_MEMORY_GROWTH=1
            -lidbfs.js
            "SHELL:--pre-js ${CMAKE_SOURCE_DIR}/web/pre.js"
            -sSTACK_SIZE=1048576
            "SHELL:--shell-file ${CMAKE_SOURCE_DIR}/web/shell.html"
            "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/assets/sprites@/assets/sprites"
            "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/assets/tilesets@/assets/tilesets"
            "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/assets/fonts@/assets/fonts"
            "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/data@/data"
            "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/maps@/maps"
            "SHELL:--exclude-file *.DS_Store")
        set_property(TARGET martebursdag APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html ${CMAKE_SOURCE_DIR}/web/pre.js)
    else()
        # native test build of the stand-in (needs SDL2 + FreeType from Homebrew)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(sdl2 REQUIRED IMPORTED_TARGET sdl2)
        pkg_check_modules(freetype REQUIRED IMPORTED_TARGET freetype2)
        target_link_libraries(martebursdag PRIVATE PkgConfig::sdl2 PkgConfig::freetype)
    endif()
endif()
#claude: web port done
