#include "Item.h"
#include "AttackItem.h"
#include "EnergyItem.h"
#include "HealthItem.h"

#include <stdexcept>

Item::~Item() = default;

std::unique_ptr<Item> Item::create(ItemType type) {
    switch (type) {
        case ItemType::HEALTH:
            return std::make_unique<HealthItem>();
        case ItemType::ENERGY:
            return std::make_unique<EnergyItem>();
        case ItemType::ATTACK:
            return std::make_unique<AttackItem>();
    }
    throw std::invalid_argument("Unknown item type");
}
