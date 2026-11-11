#pragma once

#include "Ability.h"

class Teleport : public Ability {
public:
    const char* getName() const override;
    int getEnergyCost() const override;
    bool requiresTarget() const override { return true; }
    bool apply(AbilityContext& context, int targetX, int targetY) override;
    void upgrade() override {} // Required by Ability. Rank upgrades belong to the next task.
};
