cmake_minimum_required(VERSION 4.0)
project(lb1)

set(CMAKE_CXX_STANDARD 20)

set(ARENA_SOURCES
        src/Robot.cpp
        src/Robot.h
        src/GameField.cpp
        src/GameField.h
        src/Cell.cpp
        src/Cell.h
        src/Game.cpp
        src/Game.h
        src/GameSave.cpp
        src/GameSave.h
        src/SavedGame.h
        src/Campaign.h
        src/FixedLevels.cpp
        src/FixedLevels.h
        src/RandomLevels.h
        src/PathFinder.cpp
        src/PathFinder.h
        src/Renderer.cpp
        src/Renderer.h
        src/CellStyle.h
        src/FilePalette.cpp
        src/FilePalette.h
        src/StandardPalette.cpp
        src/StandardPalette.h
        src/Command.h
        src/ConsoleInput.cpp
        src/ConsoleInput.h
        src/GameConstants.h
        src/RobotFactory.cpp
        src/RobotFactory.h
        src/VisibilitySystem.cpp
        src/VisibilitySystem.h
        src/RobotPlacement.h
        src/Ability.cpp
        src/Ability.h
        src/AbilityContext.cpp
        src/AbilityContext.h
        src/AbilityWorld.cpp
        src/AbilityWorld.h
        src/Heal.cpp
        src/Heal.h
        src/RangedAttack.cpp
        src/RangedAttack.h
        src/AreaAttack.cpp
        src/AreaAttack.h
        src/Teleport.cpp
        src/Teleport.h
        src/Status.cpp
        src/Status.h
        src/Slow.cpp
        src/Slow.h
        src/Overload.cpp
        src/Overload.h
        src/Burning.cpp
        src/Burning.h
        src/Shield.cpp
        src/Shield.h
        src/Item.cpp
        src/Item.h
        src/HealthItem.cpp
        src/HealthItem.h
        src/EnergyItem.cpp
        src/EnergyItem.h
        src/AttackItem.cpp
        src/AttackItem.h
        src/Inventory.cpp
        src/Inventory.h
        src/ItemPickup.cpp
        src/ItemPickup.h
        src/AttackBoost.cpp
        src/AttackBoost.h
)

add_executable(lb1 src/main.cpp src/ConsoleApp.cpp src/ConsoleApp.h ${ARENA_SOURCES})

file(GENERATE OUTPUT "$<TARGET_FILE_DIR:lb1>/levels.txt" INPUT "${CMAKE_CURRENT_SOURCE_DIR}/levels.txt")

file(GENERATE OUTPUT "$<TARGET_FILE_DIR:lb1>/controls.txt" INPUT "${CMAKE_CURRENT_SOURCE_DIR}/controls.txt")

file(GENERATE OUTPUT "$<TARGET_FILE_DIR:lb1>/display.txt" INPUT "${CMAKE_CURRENT_SOURCE_DIR}/display.txt")

include(CTest)
if(BUILD_TESTING)
    add_executable(robot_arena_tests tests/RegressionTests.cpp ${ARENA_SOURCES})
    target_include_directories(robot_arena_tests PRIVATE src)
    add_test(NAME robot_arena_regressions COMMAND robot_arena_tests)
endif()
