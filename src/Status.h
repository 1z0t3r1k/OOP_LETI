#pragma once

#include <memory>
#include <optional>
#include <cstddef>

class Robot;

enum class StatusType { SLOW, OVERLOAD, BURNING, SHIELD, ITEM_PICKUP, ATTACK_BOOST };

class Status {
public:
    virtual ~Status() = 0;
    virtual StatusType getType() const = 0;
    virtual const char* getName() const = 0;
    virtual int getValue() const = 0;
    virtual int getAttackBonus() const = 0;
    virtual std::unique_ptr<Status> clone() const = 0;
    virtual void merge(const Status& other) = 0;
    virtual bool onApply(Robot& robot) = 0;
    virtual bool allowsMovement() const = 0;
    virtual bool onAbilityAttempt() = 0;
    virtual int absorbDamage(int damage) = 0;
    virtual int onTurnEnd() = 0;
    virtual std::optional<std::size_t> getDamageSource() const = 0;
    virtual bool isExpired() const = 0;
};
