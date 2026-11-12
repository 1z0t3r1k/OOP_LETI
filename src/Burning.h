#pragma once

#include "Status.h"

class Burning : public Status {
private:
    int turnsLeft;
    std::optional<std::size_t> damageSource;

public:
    explicit Burning(int duration, std::optional<std::size_t> damageSource = std::nullopt);
    StatusType getType() const override { return StatusType::BURNING; }
    const char* getName() const override { return "Burning"; }
    int getValue() const override { return turnsLeft; }
    int getAttackBonus() const override { return 0; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override;
    bool onApply(Robot& robot) override { return true; }
    bool allowsMovement() const override { return true; }
    bool onAbilityAttempt() override { return true; }
    int absorbDamage(int damage) override { return damage; }
    int onTurnEnd() override;
    std::optional<std::size_t> getDamageSource() const override { return damageSource; }
    bool isExpired() const override { return turnsLeft == 0; }
};
