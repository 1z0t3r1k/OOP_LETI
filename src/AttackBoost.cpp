#include "AttackBoost.h"

#include <stdexcept>

AttackBoost::AttackBoost(int bonus, int duration)
    : bonus(bonus),
      turnsLeft(duration) {
    if (bonus <= 0 || duration <= 0) {
        throw std::invalid_argument("Attack bonus and duration must be positive");
    }
}

std::unique_ptr<Status> AttackBoost::clone() const {
    return std::make_unique<AttackBoost>(*this);
}

void AttackBoost::merge(const Status& other) {
    bonus = other.getAttackBonus();
    turnsLeft += other.getValue();
}

int AttackBoost::onTurnEnd() {
    if (turnsLeft > 0) {
        --turnsLeft;
    }
    return 0;
}
