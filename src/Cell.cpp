//
// Created by user on 10.10.2026.
//

#include "Cell.h"
#include "Robot.h"

#include <random>
#include <stdexcept>

Cell::Cell(bool walkable)
    : walkable(walkable) {
}

void Cell::setWalkable(bool walkable) {
    this->walkable = walkable;
    if (!walkable) {
        clearStatuses();
    }
}

void Cell::setMovementCost(int cost) {
    if (cost < 1) {
        throw std::invalid_argument("Invalid movement cost");
    }

    movementCost = cost;
}

void Cell::addStatus(std::unique_ptr<Status> status) {
    if (!walkable || !status || status->isExpired() || statuses.size() >= 2) {
        throw std::invalid_argument("Cell cannot receive this status");
    }
    statuses.push_back(std::move(status));
}

void Cell::applyStatuses(Robot& robot) {
    if (!walkable || !robot.isAlive() || statuses.empty()) {
        return;
    }
    std::vector<std::size_t> appliedIndices;
    for (std::size_t index = 0; index < statuses.size(); ++index) {
        if (robot.addStatus(statuses[index]->clone())) {
            appliedIndices.push_back(index);
        }
    }
    if (appliedIndices.empty()) {
        return;
    }

    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<std::size_t> choice(0, appliedIndices.size() - 1);
    std::size_t index = appliedIndices[choice(generator)];
    statuses.erase(statuses.begin() + index);
}
