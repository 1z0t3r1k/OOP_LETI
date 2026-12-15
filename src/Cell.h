//
// Created by user on 10.10.2026.
//

#ifndef LB1_CELL_H
#define LB1_CELL_H

#include "Status.h"

#include <vector>

class Robot;

class Cell {
private:
    bool walkable;
    int movementCost = 1;
    std::vector<std::unique_ptr<Status>> statuses;

public:
    Cell(bool walkable);

    bool isWalkable() const { return walkable; }

    void setWalkable(bool walkable);
    int getMovementCost() const { return movementCost; };
    void setMovementCost(int cost);
    void addStatus(std::unique_ptr<Status> status);
    void clearStatuses() { statuses.clear(); }
    std::size_t getStatusCount() const { return statuses.size(); }
    const Status& getStatus(std::size_t index) const { return *statuses.at(index); }
    void applyStatuses(Robot& robot);
};

#endif // LB1_CELL_H
