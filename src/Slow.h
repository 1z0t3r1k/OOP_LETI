#pragma once

#include "Status.h"

class Slow : public Status {
private:
    int turnsLeft;

public:
    explicit Slow(int duration = 1);
    StatusType getType() const override { return StatusType::SLOW; }
    const char* getName() const override { return "Slow"; }
    int getValue() const override { return turnsLeft; }
    int getAttackBonus() const override { return 0; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override;
    bool onApply(Robot& robot) override { return true; }
    bool allowsMovement() const override { return turnsLeft == 0; }
    bool onAbilityAttempt() override { return true; }
    int absorbDamage(int damage) override { return damage; }
    int onTurnEnd() override;
    std::optional<std::size_t> getDamageSource() const override { return std::nullopt; }
    bool isExpired() const override { return turnsLeft == 0; }
};
