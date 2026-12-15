//
// Created by user on 10.10.2026.
//

#include "GameField.h"
#include <algorithm>
#include <stdexcept>
#include <vector>
#include "GameConstants.h"
#include "Burning.h"
#include "Overload.h"
#include "Shield.h"
#include "Slow.h"
#include "ItemPickup.h"

#include <random>

#include "Cell.h"
GameField::GameField(int width, int height)
    : width(std::clamp(width, GameConstants::MIN_FIELD_SIZE, GameConstants::MAX_FIELD_SIZE)),
      height(std::clamp(height, GameConstants::MIN_FIELD_SIZE, GameConstants::MAX_FIELD_SIZE)) {
    cells.resize(this->height);
    for (auto& row : cells) {
        row.reserve(this->width);
        for (int x = 0; x < this->width; ++x) {
            row.emplace_back(true);
        }
    }
}

bool GameField::isInside(int x, int y) const {
    return x >= 0 && x < width && y >= 0 && y < height;
}

bool GameField::isWalkable(int x, int y) const {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }

    return cells[y][x].isWalkable();
}

std::pair<int, int> GameField::getRobotPosition(std::size_t robotId) const {
    for (const RobotPlacement& placement : placements) {
        if (placement.robotId == robotId) {
            return {placement.x, placement.y};
        }
    }

    throw std::out_of_range("Robot is not placed");
}

std::pair<int, int> GameField::getFactoryPosition(std::size_t factoryId) const {
    return factoryPositions.at(factoryId);
}

void GameField::setWalkable(int x, int y, bool walkable) {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }

    if (!walkable && getRobotAt(x, y).has_value()) {
        throw std::invalid_argument("Cannot block an occupied cell");
    }

    cells[y][x].setWalkable(walkable);
}

void GameField::placeRobot(std::size_t robotId, int x, int y) {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }

    if (!isWalkable(x, y) || getRobotAt(x, y).has_value()) {
        throw std::invalid_argument("Cell is unavailable");
    }

    for (const RobotPlacement& placement : placements) {
        if (placement.robotId == robotId) {
            throw std::logic_error("Robot is already placed");
        }
    }

    placements.push_back({robotId, x, y});
}

void GameField::placeFactory(int x, int y) {
    if (x < 0 || y < 0 || x >= width - 1 || y >= height - 1) {
        throw std::invalid_argument("Factory is outside the field");
    }

    for (int dy = 0; dy < 2; dy++) {
        for (int dx = 0; dx < 2; dx++) {
            int cellX = x + dx;
            int cellY = y + dy;

            if (!isWalkable(cellX, cellY) || getRobotAt(cellX, cellY).has_value()) {
                throw std::invalid_argument("Factory position is occupied");
            }
        }
    }

    factoryPositions.push_back({x, y});

    for (int dy = 0; dy < 2; dy++) {
        for (int dx = 0; dx < 2; dx++) {
            setWalkable(x + dx, y + dy, false);
        }
    }
}

MoveResult GameField::moveRobot(std::size_t robotId, int newX, int newY) {
    for (RobotPlacement& placement : placements) {
        if (placement.robotId != robotId) {
            continue;
        }

        if (!isInside(newX, newY)) {
            return MoveResult::BLOCKED;
        }

        int distance = std::abs(newX - placement.x) + std::abs(newY - placement.y);

        if (distance != 1) {
            throw std::invalid_argument("Robot can move only one cell");
        }

        if (!isWalkable(newX, newY)) {
            return MoveResult::BLOCKED;
        }

        if (getRobotAt(newX, newY).has_value()) {
            return MoveResult::OCCUPIED;
        }

        placement.x = newX;
        placement.y = newY;

        return MoveResult::MOVED;
    }

    throw std::out_of_range("Robot is not placed");
}

void GameField::removeRobot(std::size_t robotId) {
    for (std::size_t i = 0; i < placements.size(); i++) {
        if (placements[i].robotId == robotId) {
            placements.erase(placements.begin() + i);
            return;
        }
    }

    throw std::out_of_range("Robot is not placed");
}

std::optional<std::size_t> GameField::getRobotAt(int x, int y) const {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }

    for (const RobotPlacement& placement : placements) {
        if (placement.x == x && placement.y == y) {
            return placement.robotId;
        }
    }

    return std::nullopt;
}

bool GameField::isFactoryAt(int x, int y) const {
    for (const auto& position : factoryPositions) {
        int factoryX = position.first;
        int factoryY = position.second;

        if (x >= factoryX && x < factoryX + 2 && y >= factoryY && y < factoryY + 2) {
            return true;
        }
    }

    return false;
}

int GameField::getMovementCost(int x, int y) const {
    if (!isInside(x, y)) {
        throw std::out_of_range("Cell is outside the field");
    }

    return cells[y][x].getMovementCost();
}

void GameField::setMovementCost(int x, int y, int cost) {
    if (!isWalkable(x, y)) {
        throw std::invalid_argument("Cell is not walkable");
    }

    cells[y][x].setMovementCost(cost);
}

bool GameField::teleportRobot(std::size_t robotId, int x, int y) {
    for (RobotPlacement& placement : placements) {
        if (placement.robotId != robotId) {
            continue;
        }

        if (!isInside(x, y) || !isWalkable(x, y) || getRobotAt(x, y).has_value()) {
            return false;
        }

        placement.x = x;
        placement.y = y;

        return true;
    }

    throw std::out_of_range("Robot is not placed");
}

void GameField::generateStatuses(std::optional<int> cellCount) {
    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> chance(0, 99);
    std::uniform_int_distribution<int> statusChoice(0, 4);
    std::uniform_int_distribution<int> itemChoice(0, 2);

    std::vector<Cell*> freeCells;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Cell& cell = cells[y][x];
            cell.clearStatuses();
            if (!cell.isWalkable() || getRobotAt(x, y).has_value()) {
                continue;
            }
            freeCells.push_back(&cell);
        }
    }

    if (cellCount) {
        std::shuffle(freeCells.begin(), freeCells.end(), generator);
        freeCells.resize(std::clamp(*cellCount, 0, static_cast<int>(freeCells.size())));
    }

    for (Cell* cell : freeCells) {
        int roll = chance(generator);
        int count = 0;
        if (roll >= GameConstants::CELL_NO_STATUS_CHANCE + GameConstants::CELL_ONE_STATUS_CHANCE) {
            count = 2;
        } else if (cellCount || roll >= GameConstants::CELL_NO_STATUS_CHANCE) {
            count = 1;
        }

        for (int i = 0; i < count; ++i) {
            switch (statusChoice(generator)) {
                case 0:
                    cell->addStatus(std::make_unique<Slow>());
                    break;
                case 1:
                    cell->addStatus(std::make_unique<Overload>());
                    break;
                case 2:
                    cell->addStatus(std::make_unique<Burning>(GameConstants::CELL_BURNING_DURATION));
                    break;
                case 3:
                    cell->addStatus(std::make_unique<Shield>(GameConstants::CELL_SHIELD_STRENGTH));
                    break;
                case 4:
                    cell->addStatus(std::make_unique<ItemPickup>(static_cast<ItemType>(itemChoice(generator))));
                    break;
            }
        }
    }
}

void GameField::addCellStatus(int x, int y, std::unique_ptr<Status> status) {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }
    cells[y][x].addStatus(std::move(status));
}

std::size_t GameField::getCellStatusCount(int x, int y) const {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }
    return cells[y][x].getStatusCount();
}

const Status& GameField::getCellStatus(int x, int y, std::size_t index) const {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }
    return cells[y][x].getStatus(index);
}

void GameField::applyCellStatuses(Robot& robot, int x, int y) {
    if (!isInside(x, y)) {
        throw std::out_of_range("Position is outside the field");
    }
    cells[y][x].applyStatuses(robot);
}
