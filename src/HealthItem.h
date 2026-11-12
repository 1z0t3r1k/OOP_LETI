#pragma once

#include "Item.h"

class HealthItem : public Item {
public:
    ItemType getType() const override { return ItemType::HEALTH; }
    const char* getName() const override { return "Health pack"; }
    bool apply(Robot& robot) override;
};
