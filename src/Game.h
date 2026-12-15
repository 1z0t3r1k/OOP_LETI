//
// Created by user on 11.10.2026.
//

#ifndef LB1_GAME_H
#define LB1_GAME_H

#include "AbilityWorld.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "GameField.h"
#include "PathFinder.h"
#include "Robot.h"
#include "RobotFactory.h"
#include "VisibilitySystem.h"

enum class GameStatus { IN_PROGRESS, WON, LOST };

class Game : public AbilityWorld {
private:
    friend class GameSave;

    GameField field;
    VisibilitySystem visibilitySystem;
    Pathfinder pathfinder;
    GameStatus status;
    std::unordered_map<std::size_t, std::unique_ptr<Robot>> robots;
    std::size_t nextRobotId;
    std::unique_ptr<Robot> deadPlayer;
    std::vector<RobotFactory> factories;
    std::size_t playerId;
    int turn;
    int movementPointsLeft;
    int rankRewardsUsed;

    std::string lastEvent;

    explicit Game(GameField initialField);
    Robot& getRobot(std::size_t robotId);

    MoveResult moveRobot(std::size_t robotId, int newX, int newY);
    void placePlayer();
    void processNpcTurns();
    std::vector<std::size_t> getRobotIds() const;
    void processRobotStatuses();

    void spawnEnemies();

    Robot& getAbilityCaster(std::size_t robotId) override;

    const Robot* findRobotAt(int x, int y) const override;

    std::pair<int, int> getRobotPosition(std::size_t robotId) const override;

    bool dealDamage(std::size_t sourceId, int targetX, int targetY, int damage,
                    std::unique_ptr<Status> effect = nullptr) override;

    bool teleportRobot(std::size_t robotId, int x, int y) override;

    bool useAbility(std::size_t robotId, std::size_t abilityIndex, int targetX, int targetY);

    void handleRobotDeath(std::optional<std::size_t> killerId, std::size_t victimId);

public:
    Game(int width, int height, std::unique_ptr<Ability> startingAbility = nullptr);

    void startNextLevel(int width, int height);
    void addRobot(int x, int y, Team team, int rank = 1);
    GameStatus processPlayerMove(int newX, int newY);
    GameStatus finishTurn();
    const GameField& getField() const { return field; }
    std::size_t getPlayerId() const { return playerId; }

    const Robot& getPlayer() const { return deadPlayer ? *deadPlayer : getRobotById(playerId); }

    int getTurn() const { return turn; }
    GameStatus getStatus() const { return status; }

    const std::string& getLastEvent() const { return lastEvent; }

    int getEnemiesRemaining() const;

    void makeBarrier(int x, int y);

    void addFactory(int x, int y, int spawnPeriod, int enemyRank = 1);
    bool isFactoryAt(int x, int y) const;

    bool isVisible(int x, int y) const;
    bool isDiscovered(int x, int y) const;

    void makeCellSlow(int x, int y);

    int getMovementPointsLeft() const { return movementPointsLeft; };

    const Robot& getRobotById(std::size_t robotId) const;

    bool usePlayerAbility(std::size_t abilityIndex, int targetX, int targetY);
    bool usePlayerItem(std::size_t itemIndex);
    int getPendingRankRewards() const;
    bool learnPlayerAbility(std::unique_ptr<Ability> ability);
    bool upgradePlayerAbility(std::size_t abilityIndex);
    void generateCellStatuses(std::optional<int> cellCount = std::nullopt);
    void addCellStatus(int x, int y, std::unique_ptr<Status> status);
};

#endif
