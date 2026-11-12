#pragma once

#include "Status.h"

class AttackBoost : public Status {
private:
    int bonus;
    int turnsLeft;

public:
    AttackBoost(int bonus, int duration);
    StatusType getType() const override { return StatusType::ATTACK_BOOST; }
    const char* getName() const override { return "Attack boost"; }
    int getValue() const override { return turnsLeft; }
    int getAttackBonus() const override { return bonus; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override;
    bool onApply(Robot& robot) override { return true; }
    bool allowsMovement() const override { return true; }
    bool onAbilityAttempt() override { return true; }
    int absorbDamage(int damage) override { return damage; }
    int onTurnEnd() override;
    std::optional<std::size_t> getDamageSource() const override { return std::nullopt; }
    bool isExpired() const override { return turnsLeft == 0; }
};
