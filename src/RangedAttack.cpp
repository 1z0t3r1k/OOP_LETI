//
// Created by user on 06.11.2026.
//

#include "RangedAttack.h"

#include "AbilityContext.h"
#include "GameConstants.h"
#include "Burning.h"
#include "Robot.h"
#include <limits>
#include <stdexcept>

RangedAttack::RangedAttack()
    : range(GameConstants::RANGED_ATTACK_RANGE),
      damage(GameConstants::RANGED_ATTACK_DAMAGE),
      energyCost(GameConstants::RANGED_ATTACK_ENERGY_COST) {
}

const char* RangedAttack::getName() const {
    return "Ranged Attack";
}

int RangedAttack::getEnergyCost() const {
    return energyCost;
}

bool RangedAttack::apply(AbilityContext& context, int targetX, int targetY) {
    const Robot* target = context.findTargetAt(targetX, targetY);
    const Robot& caster = context.getCaster();
    if (!caster.isAlive() || target == nullptr || !target->isAlive() || target->getTeam() == caster.getTeam()) {
        return false;
    }

    if (!context.isInRange(targetX, targetY, range)) {
        return false;
    }

    return context.dealDamage(targetX, targetY, damage,
                              std::make_unique<Burning>(GameConstants::RANGED_ATTACK_BURNING_DURATION,
                                                        context.getCasterId()));
}

void RangedAttack::upgrade() {
    if (damage > std::numeric_limits<int>::max() - GameConstants::RANGED_ATTACK_UPGRADE_DAMAGE) {
        throw std::overflow_error("Ranged attack damage overflow");
    }
    damage += GameConstants::RANGED_ATTACK_UPGRADE_DAMAGE;
}
