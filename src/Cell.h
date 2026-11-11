//
// Created by user on 10.10.2026.
//

#ifndef LB1_CELL_H
#define LB1_CELL_H


class Cell {
private:
    bool walkable;
    int movementCost = 1;

public:
    Cell(bool walkable);

    bool isWalkable() const { return walkable; }

    void setWalkable(bool walkable);
    int getMovementCost() const { return movementCost; };
    void setMovementCost(int cost);
};


#endif // LB1_CELL_H
