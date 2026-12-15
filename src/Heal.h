//
// Created by user on 05.11.2026.
//

#ifndef LB2_HEAL_H
#define LB2_HEAL_H

#include "Ability.h"

class Heal : public Ability {
private:
    friend class GameSave;

    int healingAmount;
    int energyCost;

public:
    Heal();

    const char* getName() const override;
    AbilityType getType() const override { return AbilityType::HEAL; }
    int getEnergyCost() const override;
    bool requiresTarget() const override { return false; }

    bool apply(AbilityContext& context, int targetX, int targetY) override;

    void upgrade() override;
    bool canUpgrade() const override { return true; }
};

#endif
