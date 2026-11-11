#pragma once

#include "Ability.h"

class Teleport : public Ability {
private:
    int energyCost;

public:
    Teleport();
    const char* getName() const override;
    AbilityType getType() const override { return AbilityType::TELEPORT; }
    int getEnergyCost() const override;
    bool requiresTarget() const override { return true; }
    bool apply(AbilityContext& context, int targetX, int targetY) override;
    void upgrade() override;
    bool canUpgrade() const override;
};
