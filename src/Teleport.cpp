#include "Teleport.h"

#include "AbilityContext.h"
#include "GameConstants.h"

const char* Teleport::getName() const {
    return "Teleport";
}

int Teleport::getEnergyCost() const {
    return GameConstants::TELEPORT_ENERGY_COST;
}

bool Teleport::apply(AbilityContext& context, int targetX, int targetY) {
    return context.isInRange(targetX, targetY, GameConstants::TELEPORT_RANGE) &&
           context.teleportCaster(targetX, targetY);
}
