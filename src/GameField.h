//
// Created by user on 10.10.2026.
//

#ifndef LB1_GAMEFIELD_H
#define LB1_GAMEFIELD_H
#include <optional>
#include <vector>
#include "RobotPlacement.h"

#include "Cell.h"

enum class MoveResult { MOVED, BLOCKED, OCCUPIED };

class GameField {
private:
    int width;
    int height;
    std::vector<std::vector<Cell>> cells;
    // TODO сделать отдельную структуру данных для хранения роботов и их позиций
    // TODO или хранить все в одном векторе просто парой (robotId, robotPosition (x,y))
    // std::vector<std::vector<std::optional<std::size_t>>> occupants;
    // std::vector<std::optional<std::pair<int, int>>> robotPositions;
    std::vector<RobotPlacement> placements;
    std::vector<std::pair<int, int>> factoryPositions;

    bool isInside(int x, int y) const;

public:
    GameField(int width, int height);

    bool isWalkable(int x, int y) const;
    void setWalkable(int x, int y, bool walkable);
    void placeRobot(std::size_t robotId, int x, int y);
    void placeFactory(int x, int y);
    MoveResult moveRobot(std::size_t robotId, int newX, int newY);
    void removeRobot(std::size_t robotId);
    std::optional<std::size_t> getRobotAt(int x, int y) const;
    bool isFactoryAt(int x, int y) const;


    int getWidth() const { return width; }
    int getHeight() const { return height; }
    std::pair<int, int> getRobotPosition(std::size_t robotId) const;
    std::pair<int, int> getFactoryPosition(std::size_t factoryId) const;

    int getMovementCost(int x, int y) const;
    void setMovementCost(int x, int y, int cost);
    bool teleportRobot(std::size_t robotId, int x, int y);
    void generateStatuses();
    void addCellStatus(int x, int y, std::unique_ptr<Status> status);
    std::size_t getCellStatusCount(int x, int y) const;
    void applyCellStatuses(Robot& robot, int x, int y);
};

#endif
