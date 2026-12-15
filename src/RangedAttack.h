//
// Created by user on 06.11.2026.
//

#ifndef LB1_RANGEDATTACK_H
#define LB1_RANGEDATTACK_H
#include "Ability.h"

class RangedAttack : public Ability {
private:
    friend class GameSave;

    int range;
    int damage;
    int energyCost;

public:
    RangedAttack();

    const char* getName() const override;
    AbilityType getType() const override { return AbilityType::RANGED_ATTACK; }
    int getEnergyCost() const override;
    bool requiresTarget() const override { return true; }

    bool apply(AbilityContext& context, int targetX, int targetY) override;

    void upgrade() override;
    bool canUpgrade() const override { return true; }
};

#endif // LB1_RANGEDATTACK_H
