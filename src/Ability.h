//
// Created by user on 05.11.2026.
//


#ifndef LB2_ABILITY_H
#define LB2_ABILITY_H

class AbilityContext;

enum class AbilityType { AREA_ATTACK, RANGED_ATTACK, HEAL, TELEPORT };

class Ability {
public:
    virtual ~Ability() = 0;

    virtual const char* getName() const = 0;
    virtual AbilityType getType() const = 0;
    virtual int getEnergyCost() const = 0;
    virtual bool requiresTarget() const = 0;

    virtual bool apply(
        AbilityContext& context,
        int targetX,
        int targetY
    ) = 0;

    virtual void upgrade() = 0;
    virtual bool canUpgrade() const = 0;
};

#endif
