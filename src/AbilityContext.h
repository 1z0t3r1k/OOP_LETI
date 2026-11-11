//
// Created by user on 05.11.2026.
//


#ifndef LB2_ABILITYCONTEXT_H
#define LB2_ABILITYCONTEXT_H

#include <cstddef>
#include <utility>

class Robot;
class AbilityWorld;

class AbilityContext {
private:
    AbilityWorld& world;
    std::size_t casterId;

public:
    AbilityContext(AbilityWorld& world, std::size_t casterId);

    Robot& getCaster() const;

    std::pair<int, int> getCasterPosition() const;
    bool isInRange(int x, int y, int range) const;

    const Robot* findTargetAt(int x, int y) const;

    bool dealDamage(int x, int y, int damage);

    bool teleportCaster(int x, int y);
};

#endif
