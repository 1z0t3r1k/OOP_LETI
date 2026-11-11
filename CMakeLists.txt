cmake_minimum_required(VERSION 4.0)
project(lb1)

set(CMAKE_CXX_STANDARD 20)

add_executable(lb1 src/main.cpp
        src/Robot.cpp
        src/Robot.h
        src/GameField.cpp
        src/GameField.h
        src/Cell.cpp
        src/Cell.h
        src/Game.cpp
        src/Game.h
        src/PathFinder.cpp
        src/PathFinder.h
        src/Renderer.cpp
        src/Renderer.h
        src/ConsoleApp.cpp
        src/ConsoleApp.h
        src/GameConstants.h
        src/RobotFactory.cpp
        src/RobotFactory.h
        VisibilitySystem.cpp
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
)

include(CTest)
if(BUILD_TESTING)
    add_executable(robot_arena_tests
        tests/RegressionTests.cpp
        src/Robot.cpp
        src/GameField.cpp
        src/Cell.cpp
        src/Game.cpp
        src/PathFinder.cpp
        src/RobotFactory.cpp
        src/Renderer.cpp
        VisibilitySystem.cpp
        src/Ability.cpp
        src/AbilityContext.cpp
        src/AbilityWorld.cpp
        src/Heal.cpp
        src/RangedAttack.cpp
        src/AreaAttack.cpp
        src/Teleport.cpp
        src/Status.cpp
        src/Slow.cpp
        src/Overload.cpp
        src/Burning.cpp
        src/Shield.cpp
    )
    target_include_directories(robot_arena_tests PRIVATE src)
    add_test(NAME robot_arena_regressions COMMAND robot_arena_tests)
endif()
