//
// Created by user on 14.10.2026.
//

#include "RobotFactory.h"
#include <stdexcept>

RobotFactory::RobotFactory(int spawnPeriod)
    : spawnPeriod(spawnPeriod) {

    if (spawnPeriod <= 0) {
        throw std::invalid_argument("Invalid spawn period");
    }
}

bool RobotFactory::shouldSpawn(int turn) const {
    return turn % spawnPeriod == 0;
}