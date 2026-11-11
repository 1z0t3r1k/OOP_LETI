//
// Created by user on 14.10.2026.
//

#ifndef LB1_ROBOTFACTORY_H
#define LB1_ROBOTFACTORY_H

class RobotFactory {
private:
    // TODO раз в Robot не хранит координаты, то и RobotFactory логично не хранить координаты, так как эти объекты примерно на одном уровне
    // int x;
    // int y;
    int spawnPeriod;

public:
    RobotFactory(int x, int y, int spawnPeriod);

    RobotFactory(int spawnPeriod);
    bool shouldSpawn(int turn) const;
};

#endif // LB1_ROBOTFACTORY_H
