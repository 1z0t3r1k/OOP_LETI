//
// Created by user on 11.10.2026.
//

#ifndef LB1_PATHFINDER_H
#define LB1_PATHFINDER_H

#include <optional>
#include <utility>

class GameField;

class Pathfinder {
private:
    bool inBound(int x, int y, int width, int height) const;

public:
    std::optional<std::pair<int, int>> findNextStep(const GameField &field, std::pair<int, int> start,
                                                    std::pair<int, int> goal) const;
};

#endif
