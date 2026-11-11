#pragma once

#include "Status.h"

class Burning : public Status {
private:
    int turnsLeft;

public:
    explicit Burning(int duration);
    StatusType getType() const override { return StatusType::BURNING; }
    const char* getName() const override { return "Burning"; }
    int getValue() const override { return turnsLeft; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override;
    bool allowsMovement() const override { return true; }
    bool onAbilityAttempt() override { return true; }
    int absorbDamage(int damage) override { return damage; }
    int onTurnEnd() override;
    bool isExpired() const override { return turnsLeft == 0; }
};
