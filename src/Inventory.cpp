#include "Inventory.h"
#include "Robot.h"

#include <stdexcept>

void Inventory::addItem(std::unique_ptr<Item> item) {
    if (!item) {
        throw std::invalid_argument("Item cannot be null");
    }
    items.push_back(std::move(item));
}

bool Inventory::useItem(std::size_t index, Robot& robot) {
    if (!robot.isAlive() || index >= items.size()) {
        return false;
    }
    if (!items[index]->apply(robot)) {
        return false;
    }
    items.erase(items.begin() + index);
    return true;
}
