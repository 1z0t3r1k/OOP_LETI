//
// Created by user on 05.11.2026.
//

#ifndef LB2_ABILITYWORLD_H
#define LB2_ABILITYWORLD_H

#include <cstddef>
#include <utility>
#include "Status.h"

class Robot;

class AbilityWorld {
public:
    virtual ~AbilityWorld() = default;

    virtual Robot& getAbilityCaster(std::size_t robotId) = 0;

    virtual const Robot* findRobotAt(int x, int y) const = 0;

    virtual std::pair<int, int> getRobotPosition(
        std::size_t robotId
    ) const = 0;

    virtual bool dealDamage(
        std::size_t sourceId,
        int targetX,
        int targetY,
        int damage,
        std::unique_ptr<Status> effect = nullptr
    ) = 0;

    virtual bool teleportRobot(
        std::size_t robotId,
        int x,
        int y
    ) = 0;
};

#endif
