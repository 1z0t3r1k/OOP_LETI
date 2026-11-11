//
// Created by user on 11.10.2026.
//

#include <array>


#include "GameField.h"
#include "Pathfinder.h"

#include <queue>
#include <vector>

bool Pathfinder::inBound(int x, int y, int width, int height) const {
    return x >= 0 && x < width && y >= 0 && y < height;
}

std::optional<std::pair<int, int>> Pathfinder::findNextStep(const GameField &field, std::pair<int, int> start,
                                                            std::pair<int, int> goal) const {

    int width = field.getWidth();
    int height = field.getHeight();

    if (!inBound(start.first, start.second, width, height) || !inBound(goal.first, goal.second, width, height) ||
        start == goal) {
        return std::nullopt;
    }

    std::queue<std::pair<int, int>> queue;

    std::array<std::array<int, 2>, 4> directions = {{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};

    std::vector<std::vector<std::optional<std::pair<int, int>>>> parents(
            height, std::vector<std::optional<std::pair<int, int>>>(width, std::nullopt));

    queue.push(start);
    parents[start.second][start.first] = start;

    while (!queue.empty()) {
        auto current = queue.front();
        queue.pop();
        int x = current.first;
        int y = current.second;

        for (auto direction: directions) {
            int nx = x + direction[0];
            int ny = y + direction[1];

            if (!inBound(nx, ny, width, height)) {
                continue;
            }

            if (parents[ny][nx].has_value() || !field.isWalkable(nx, ny)) {
                continue;
            }

            bool isGoal = nx == goal.first && ny == goal.second;
            bool isOccupied = field.getRobotAt(nx, ny).has_value();

            if (isOccupied && !isGoal) {
                continue;
            }

            queue.emplace(nx, ny);
            parents[ny][nx] = current;
        }
    }

    auto step = goal;

    if (!parents[goal.second][goal.first].has_value()) {
        return std::nullopt;
    }

    while (parents[step.second][step.first].value() != start) {
        step = parents[step.second][step.first].value();
    }

    return step;
}
