#pragma once

#include <memory>

class Robot;

enum class ItemType { HEALTH, ENERGY, ATTACK };

class Item {
public:
    virtual ~Item() = 0;
    virtual ItemType getType() const = 0;
    virtual const char* getName() const = 0;
    virtual bool apply(Robot& robot) = 0;

    static std::unique_ptr<Item> create(ItemType type);
};
