#include "Shield.h"

#include <algorithm>
#include <stdexcept>

Shield::Shield(int strength)
    : strength(strength) {
    if (strength <= 0) {
        throw std::invalid_argument("Shield strength must be positive");
    }
}

std::unique_ptr<Status> Shield::clone() const {
    return std::make_unique<Shield>(*this);
}

void Shield::merge(const Status& other) {
    strength += other.getValue();
}

int Shield::absorbDamage(int damage) {
    int blockedDamage = std::min(strength, damage);
    strength -= blockedDamage;
    return damage - blockedDamage;
}
