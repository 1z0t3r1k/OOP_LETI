//
// Created by user on 10.10.2026.
//

#include "Cell.h"

#include <stdexcept>

Cell::Cell(bool walkable) : walkable(walkable) {}

void Cell::setWalkable(bool walkable) { this->walkable = walkable; }

void Cell::setMovementCost(int cost) {
    if (cost < 1) {
        throw std::invalid_argument("Invalid movement cost");
    }

    movementCost = cost;
}
