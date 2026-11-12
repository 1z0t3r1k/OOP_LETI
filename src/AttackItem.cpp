#include "AttackItem.h"
#include "AttackBoost.h"
#include "GameConstants.h"
#include "Robot.h"

bool AttackItem::apply(Robot& robot) {
    if (!robot.isAlive()) {
        return false;
    }
    robot.addStatus(std::make_unique<AttackBoost>(GameConstants::ITEM_ATTACK_BONUS,
                                                 GameConstants::ITEM_ATTACK_DURATION));
    return true;
}
