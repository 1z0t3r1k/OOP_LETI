//
// Created by user on 04.11.2026.
//

#include "src/VisibilitySystem.h"

#include <cstdlib>
#include <stdexcept>

VisibilitySystem::VisibilitySystem(int width, int height)
    : width(width), height(height) {

    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Invalid visibility field size");
    }

    visible.assign(height, std::vector<bool>(width, false));
    discovered.assign(height, std::vector<bool>(width, false));
}

void VisibilitySystem::update(
    const std::pair<int, int>& playerPosition,
    int range
) {
    if (playerPosition.first < 0 || playerPosition.first >= width ||
        playerPosition.second < 0 || playerPosition.second >= height) {
        throw std::out_of_range("Player position is outside the visibility field");
    }
    if (range < 0) {
        throw std::invalid_argument("Visibility range cannot be negative");
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            bool inRange =
                std::abs(x - playerPosition.first) <= range &&
                std::abs(y - playerPosition.second) <= range;

            visible[y][x] = inRange;

            if (inRange) {
                discovered[y][x] = true;
            }
        }
    }
}

bool VisibilitySystem::isVisible(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw std::out_of_range("Position is outside the visibility field");
    }
    return visible[y][x];
}

bool VisibilitySystem::isDiscovered(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw std::out_of_range("Position is outside the visibility field");
    }
    return discovered[y][x];
}
