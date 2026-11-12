#pragma once

#include "Item.h"

#include <vector>

class Inventory {
private:
    std::vector<std::unique_ptr<Item>> items;

public:
    void addItem(std::unique_ptr<Item> item);
    bool useItem(std::size_t index, Robot& robot);
    std::size_t getItemCount() const { return items.size(); }
    const Item& getItem(std::size_t index) const { return *items.at(index); }
};
