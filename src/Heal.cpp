//
// Created by user on 05.11.2026.
//

#include "Heal.h"

#include "AbilityContext.h"
#include "GameConstants.h"
#include "Robot.h"
#include <limits>
#include <stdexcept>

Heal::Heal()
    : healingAmount(GameConstants::ABILITY_HEAL_AMOUNT),
      energyCost(GameConstants::HEAL_ENERGY_COST) {
}

const char* Heal::getName() const {
    return "Heal";
}

int Heal::getEnergyCost() const {
    return energyCost;
}

bool Heal::apply(AbilityContext& context, int targetX, int targetY) {
    Robot& caster = context.getCaster();

    if (!caster.isAlive() || caster.getHealth() == caster.getMaxHealth()) {
        return false;
    }

    caster.heal(healingAmount);
    return true;
}

void Heal::upgrade() {
    if (healingAmount > std::numeric_limits<int>::max() - GameConstants::HEAL_UPGRADE_AMOUNT) {
        throw std::overflow_error("Healing amount overflow");
    }
    healingAmount += GameConstants::HEAL_UPGRADE_AMOUNT;
}
