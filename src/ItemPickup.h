#pragma once

#include "Item.h"
#include "Status.h"

class ItemPickup : public Status {
private:
    ItemType itemType;
    bool active = true;

public:
    explicit ItemPickup(ItemType itemType)
        : itemType(itemType) {}
    ItemType getItemType() const { return itemType; }
    StatusType getType() const override { return StatusType::ITEM_PICKUP; }
    const char* getName() const override { return "Item pickup"; }
    int getValue() const override { return active ? 1 : 0; }
    int getAttackBonus() const override { return 0; }
    std::unique_ptr<Status> clone() const override;
    void merge(const Status& other) override {}
    bool onApply(Robot& robot) override;
    bool allowsMovement() const override { return true; }
    bool onAbilityAttempt() override { return true; }
    int absorbDamage(int damage) override { return damage; }
    int onTurnEnd() override { return 0; }
    std::optional<std::size_t> getDamageSource() const override { return std::nullopt; }
    bool isExpired() const override { return !active; }
};
