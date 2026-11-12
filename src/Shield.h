#pragma once

#include "Status.h"

class Shield : public Status {
private:
    int strength;

public:
    explicit Shield(int strength);
    StatusType getType() const override { return StatusType::SHIELD; }
    const char* getName() const override { return "Shield"; }
    int getValue() const override { return strength; }
    int getAttackBonus() const override { return 0; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override;
    bool onApply(Robot& robot) override { return true; }
    bool allowsMovement() const override { return true; }
    bool onAbilityAttempt() override { return true; }
    int absorbDamage(int damage) override;
    int onTurnEnd() override { return 0; }
    std::optional<std::size_t> getDamageSource() const override { return std::nullopt; }
    bool isExpired() const override { return strength == 0; }
};
