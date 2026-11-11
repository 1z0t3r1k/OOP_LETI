#include "Teleport.h"

#include "AbilityContext.h"
#include "GameConstants.h"

#include <algorithm>

Teleport::Teleport()
    : energyCost(GameConstants::TELEPORT_ENERGY_COST) {
}

const char* Teleport::getName() const {
    return "Teleport";
}

int Teleport::getEnergyCost() const {
    return energyCost;
}

bool Teleport::apply(AbilityContext& context, int targetX, int targetY) {
    return context.isInRange(targetX, targetY, GameConstants::TELEPORT_RANGE) &&
           context.teleportCaster(targetX, targetY);
}

void Teleport::upgrade() {
    energyCost = std::max(GameConstants::TELEPORT_MIN_ENERGY_COST,
                          energyCost - GameConstants::TELEPORT_UPGRADE_ENERGY_REDUCTION);
}

bool Teleport::canUpgrade() const {
    return energyCost > GameConstants::TELEPORT_MIN_ENERGY_COST;
}
