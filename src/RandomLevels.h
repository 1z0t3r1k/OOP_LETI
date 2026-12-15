#ifndef LB1_RANDOMLEVELS_H
#define LB1_RANDOMLEVELS_H

#include "Game.h"
#include "GameConstants.h"

#include <algorithm>
#include <random>
#include <vector>

template <int levelCount> class RandomLevels {
private:
    static_assert(levelCount >= 0);

    unsigned seed;

public:
    explicit RandomLevels(unsigned seed = std::random_device{}())
        : seed(seed) {}

    bool hasLevel(int level) const { return level > 0 && (levelCount == 0 || level <= levelCount); }

    std::pair<int, int> getLevelSize(int level) const {
        int size = 7 + std::min(level, GameConstants::MAX_FIELD_SIZE - 7);
        return {size, size};
    }

    void setupLevel(Game& game, int level) {
        std::seed_seq levelSeed{seed, static_cast<unsigned>(level)};
        std::mt19937 generator(levelSeed);
        const GameField& field = game.getField();
        int width = field.getWidth();
        int height = field.getHeight();
        game.addFactory(width - 2, height - 2, 3, level);

        std::vector<std::pair<int, int>> wallPositions;
        for (int y = 2; y < height - 2; y += 2) {
            for (int x = 2; x < width - 2; x += 2) {
                wallPositions.emplace_back(x, y);
            }
        }
        std::shuffle(wallPositions.begin(), wallPositions.end(), generator);
        for (int i = 0; i < width / 2; ++i) {
            auto [x, y] = wallPositions[i];
            game.makeBarrier(x, y);
        }

        std::vector<std::pair<int, int>> freePositions;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (x + y >= 5 && field.isWalkable(x, y)) {
                    freePositions.emplace_back(x, y);
                }
            }
        }
        std::shuffle(freePositions.begin(), freePositions.end(), generator);
        for (int i = 0; i < 3; ++i) {
            auto [x, y] = freePositions[i];
            game.addRobot(x, y, Team::ENEMY, level);
        }
        auto [slowX, slowY] = freePositions[3];
        game.makeCellSlow(slowX, slowY);
        game.generateCellStatuses(4 + 2 * (level - 1));
    }
};

#endif
