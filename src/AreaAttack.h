#pragma once

#include "Ability.h"

class AreaAttack : public Ability {
private:
    friend class GameSave;

    int range;

public:
    AreaAttack();
    const char* getName() const override;
    AbilityType getType() const override { return AbilityType::AREA_ATTACK; }
    int getEnergyCost() const override;
    bool requiresTarget() const override { return false; }
    bool apply(AbilityContext& context, int targetX, int targetY) override;
    void upgrade() override;
    bool canUpgrade() const override { return true; }
};
