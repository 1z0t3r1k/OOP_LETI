#include "EnergyItem.h"
#include "GameConstants.h"
#include "Robot.h"

bool EnergyItem::apply(Robot& robot) {
    if (!robot.isAlive() || robot.getEnergy() == robot.getMaxEnergy()) {
        return false;
    }
    robot.restoreEnergy(GameConstants::ITEM_ENERGY_AMOUNT);
    return true;
}
