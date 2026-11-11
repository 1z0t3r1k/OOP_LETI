//
// Created by user on 06.11.2026.
//

#ifndef LB1_RANGEDATTACK_H
#define LB1_RANGEDATTACK_H
#include "Ability.h"

class RangedAttack : public Ability {
private:
    int range;
    int damage;
    int energyCost;

public:
    RangedAttack();

    const char* getName() const override;
    int getEnergyCost() const override;
    bool requiresTarget() const override { return true; }

    bool apply(AbilityContext& context, int targetX, int targetY) override;

    void upgrade() override;
};

#endif // LB1_RANGEDATTACK_H
