#pragma once

#include "Status.h"

class Overload : public Status {
private:
    bool active = true;

public:
    StatusType getType() const override { return StatusType::OVERLOAD; }
    const char* getName() const override { return "Overload"; }
    int getValue() const override { return active ? 1 : 0; }
    int getAttackBonus() const override { return 0; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override;
    bool onApply(Robot& robot) override { return true; }
    bool allowsMovement() const override { return true; }
    bool onAbilityAttempt() override;
    int absorbDamage(int damage) override { return damage; }
    int onTurnEnd() override { return 0; }
    std::optional<std::size_t> getDamageSource() const override { return std::nullopt; }
    bool isExpired() const override { return !active; }
};
