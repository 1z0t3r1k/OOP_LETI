//
// Created by user on 14.10.2026.
//

#ifndef LB1_ROBOTFACTORY_H
#define LB1_ROBOTFACTORY_H

class RobotFactory {
private:
    int spawnPeriod;
    int enemyRank;

public:
    explicit RobotFactory(int spawnPeriod, int enemyRank = 1);
    int getEnemyRank() const { return enemyRank; }
    int getSpawnPeriod() const { return spawnPeriod; }
    bool shouldSpawn(int turn) const;
};

#endif // LB1_ROBOTFACTORY_H
