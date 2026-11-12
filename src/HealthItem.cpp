#include "HealthItem.h"
#include "GameConstants.h"
#include "Robot.h"

bool HealthItem::apply(Robot& robot) {
    if (!robot.isAlive() || robot.getHealth() == robot.getMaxHealth()) {
        return false;
    }
    robot.heal(GameConstants::ITEM_HEAL_AMOUNT);
    return true;
}
