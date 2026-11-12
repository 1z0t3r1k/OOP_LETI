#pragma once

#include "Item.h"

class AttackItem : public Item {
public:
    ItemType getType() const override { return ItemType::ATTACK; }
    const char* getName() const override { return "Attack booster"; }
    bool apply(Robot& robot) override;
};
