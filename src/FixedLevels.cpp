#include "FixedLevels.h"

#include "Burning.h"
#include "GameConstants.h"
#include "ItemPickup.h"
#include "Overload.h"
#include "Shield.h"
#include "Slow.h"

#include <fstream>
#include <stdexcept>

FixedLevels::FixedLevels(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open levels.txt");
    }

    while (input >> std::ws && !input.eof()) {
        int width;
        int height;
        if (!(input >> width >> height) || width < GameConstants::MIN_FIELD_SIZE ||
            width > GameConstants::MAX_FIELD_SIZE || height < GameConstants::MIN_FIELD_SIZE ||
            height > GameConstants::MAX_FIELD_SIZE) {
            throw std::runtime_error("Invalid fixed level size");
        }

        std::vector<std::string> rows(height);
        bool hasEnemy = false;
        for (auto& row : rows) {
            if (!(input >> row) || row.size() != static_cast<std::size_t>(width) ||
                row.find_first_not_of(".#~EAFSOBHIKJ") != std::string::npos) {
                throw std::runtime_error("Invalid fixed level row");
            }
            hasEnemy = hasEnemy || row.find('E') != std::string::npos;
        }
        if (!hasEnemy || rows[1][1] != '.') {
            throw std::runtime_error("Fixed level requires enemies and a free player spawn at (1, 1)");
        }
        std::vector<std::vector<bool>> factoryCells(height, std::vector<bool>(width, false));
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (rows[y][x] != 'F') {
                    continue;
                }
                if (x + 1 == width || y + 1 == height) {
                    throw std::runtime_error("Fixed level factory does not fit on the field");
                }
                for (int dy = 0; dy < 2; ++dy) {
                    for (int dx = 0; dx < 2; ++dx) {
                        if (factoryCells[y + dy][x + dx] || ((dx != 0 || dy != 0) && rows[y + dy][x + dx] != '.')) {
                            throw std::runtime_error("Fixed level factory requires a free 2 x 2 area");
                        }
                        factoryCells[y + dy][x + dx] = true;
                    }
                }
            }
        }
        levels.push_back(std::move(rows));
    }
    if (levels.empty() || input.bad()) {
        throw std::runtime_error("Invalid levels.txt");
    }
}

bool FixedLevels::hasLevel(int level) const {
    return level > 0 && static_cast<std::size_t>(level) <= levels.size();
}

std::pair<int, int> FixedLevels::getLevelSize(int level) const {
    const auto& rows = levels.at(level - 1);
    return {static_cast<int>(rows[0].size()), static_cast<int>(rows.size())};
}

void FixedLevels::setupLevel(Game& game, int level) const {
    const auto& rows = levels.at(level - 1);
    auto [width, height] = getLevelSize(level);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            switch (rows[y][x]) {
                case '#':
                    game.makeBarrier(x, y);
                    break;
                case '~':
                    game.makeCellSlow(x, y);
                    break;
                case 'E':
                    game.addRobot(x, y, Team::ENEMY);
                    break;
                case 'A':
                    game.addRobot(x, y, Team::PLAYER);
                    break;
                case 'F':
                    game.addFactory(x, y, 3);
                    break;
                case 'S':
                    game.addCellStatus(x, y, std::make_unique<Slow>());
                    break;
                case 'O':
                    game.addCellStatus(x, y, std::make_unique<Overload>());
                    break;
                case 'B':
                    game.addCellStatus(x, y, std::make_unique<Burning>(GameConstants::CELL_BURNING_DURATION));
                    break;
                case 'H':
                    game.addCellStatus(x, y, std::make_unique<Shield>(GameConstants::CELL_SHIELD_STRENGTH));
                    break;
                case 'I':
                    game.addCellStatus(x, y, std::make_unique<ItemPickup>(ItemType::HEALTH));
                    break;
                case 'K':
                    game.addCellStatus(x, y, std::make_unique<ItemPickup>(ItemType::ENERGY));
                    break;
                case 'J':
                    game.addCellStatus(x, y, std::make_unique<ItemPickup>(ItemType::ATTACK));
                    break;
            }
        }
    }
}
