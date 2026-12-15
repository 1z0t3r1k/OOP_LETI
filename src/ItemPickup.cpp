#include "ItemPickup.h"
#include "Robot.h"

std::unique_ptr<Status> ItemPickup::clone() const {
    return std::make_unique<ItemPickup>(*this);
}

bool ItemPickup::onApply(Robot& robot) {
    if (!robot.hasInventory()) {
        return false;
    }
    robot.getInventory().addItem(Item::create(itemType));
    active = false;
    return true;
}
