//
// Created by user on 05.11.2026.
//


#include "AbilityContext.h"
#include "AbilityWorld.h"

#include <cstdlib>

AbilityContext::AbilityContext(
    AbilityWorld& world,
    std::size_t casterId
) : world(world), casterId(casterId) {
}

Robot& AbilityContext::getCaster() const {
    return world.getAbilityCaster(casterId);
}

std::pair<int, int> AbilityContext::getCasterPosition() const {
    return world.getRobotPosition(casterId);
}

bool AbilityContext::isInRange(int x, int y, int range) const {
    auto [casterX, casterY] = getCasterPosition();
    return std::abs(static_cast<long long>(x) - casterX) +
           std::abs(static_cast<long long>(y) - casterY) <= range;
}

const Robot* AbilityContext::findTargetAt(int x, int y) const {
    return world.findRobotAt(x, y);
}

bool AbilityContext::dealDamage(int x, int y, int damage, std::unique_ptr<Status> effect) {
    return world.dealDamage(casterId, x, y, damage, std::move(effect));
}

bool AbilityContext::teleportCaster(int x, int y) {
    return world.teleportRobot(casterId, x, y);
}
