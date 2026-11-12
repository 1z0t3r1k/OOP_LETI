#pragma once

#include "Item.h"

class EnergyItem : public Item {
public:
    ItemType getType() const override { return ItemType::ENERGY; }
    const char* getName() const override { return "Energy pack"; }
    bool apply(Robot& robot) override;
};
