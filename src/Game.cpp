//
// Created by user on 11.10.2026.
//

#include "Game.h"

#include "AbilityContext.h"
#include "GameConstants.h"
#include "Heal.h"
#include "Teleport.h"

#include <algorithm>
#include <random>
#include <stdexcept>

Game::Game(GameField initialField)
    : field(std::move(initialField)),
      visibilitySystem(field.getWidth(), field.getHeight()),
      status(GameStatus::IN_PROGRESS),
      nextRobotId(1),
      playerId(0),
      turn(1),
      movementPointsLeft(0),
      rankRewardsUsed(0) {
}

Game::Game(int width, int height, std::unique_ptr<Ability> startingAbility)
    : Game(GameField(width, height)) {
    robots.emplace(playerId, std::make_unique<Robot>(GameConstants::PLAYER_HEALTH, GameConstants::PLAYER_ATTACK,
                                                     GameConstants::PLAYER_ENERGY, GameConstants::INITIAL_XP_THRESHOLD,
                                                     Team::PLAYER, true));
    if (startingAbility) {
        getRobot(playerId).addAbility(std::move(startingAbility));
    }

    placePlayer();
}

void Game::startNextLevel(int width, int height) {
    if (status != GameStatus::WON) {
        throw std::logic_error("The current level must be won first");
    }

    field = GameField(width, height);
    visibilitySystem = VisibilitySystem(field.getWidth(), field.getHeight());
    std::erase_if(robots, [this](const auto& entry) { return entry.first != playerId; });
    factories.clear();
    getRobot(playerId).resetForNextLevel();

    status = GameStatus::IN_PROGRESS;
    turn = 1;
    lastEvent.clear();
    placePlayer();
}

void Game::placePlayer() {
    field.placeRobot(playerId, 1, 1);
    movementPointsLeft = getPlayer().getSpeed();

    visibilitySystem.update(field.getRobotPosition(playerId), getPlayer().getVisibilityRange());
}

Robot& Game::getRobot(std::size_t robotId) {
    return *robots.at(robotId);
}

const Robot& Game::getRobotById(std::size_t robotId) const {
    return *robots.at(robotId);
}

void Game::handleRobotDeath(std::optional<std::size_t> killerId, std::size_t victimId) {
    auto victim = robots.find(victimId);
    if (victim == robots.end() || victim->second->isAlive()) {
        return;
    }

    const bool enemyDefeated = victim->second->getTeam() == Team::ENEMY;
    field.removeRobot(victimId);
    if (victimId == playerId) {
        deadPlayer = std::move(victim->second);
    }
    robots.erase(victim);

    if (victimId == playerId) {
        status = GameStatus::LOST;
    } else if (enemyDefeated && getEnemiesRemaining() == 0) {
        status = GameStatus::WON;
    }

    if (enemyDefeated && killerId == playerId) {
        getRobot(playerId).gainExperience(GameConstants::XP_PER_KILL);
        lastEvent = "Enemy destroyed! +" + std::to_string(GameConstants::XP_PER_KILL) + " XP";
    }
}

void Game::addRobot(int x, int y, Team team, int rank) {
    if (rank < 1) {
        throw std::invalid_argument("Robot rank must be positive");
    }

    std::size_t robotId = nextRobotId;
    auto robot = std::make_unique<Robot>(GameConstants::ENEMY_HEALTH, GameConstants::ENEMY_ATTACK,
                                         GameConstants::ENEMY_ENERGY, GameConstants::INITIAL_XP_THRESHOLD, team);

    if (rank > 1) {
        robot->gainExperience((rank - 1) * GameConstants::INITIAL_XP_THRESHOLD);
    }

    if (team == Team::ENEMY) {
        static std::mt19937 generator(std::random_device{}());
        std::uniform_int_distribution<int> abilityChoice(0, 1);
        int choice = abilityChoice(generator);

        if (choice == 0) {
            robot->addAbility(std::make_unique<Heal>());
        } else {
            robot->addAbility(std::make_unique<Teleport>());
        }
    }

    robots.emplace(robotId, std::move(robot));
    try {
        field.placeRobot(robotId, x, y);
    } catch (...) {
        robots.erase(robotId);
        throw;
    }

    ++nextRobotId;
}

MoveResult Game::moveRobot(std::size_t robotId, int newX, int newY) {
    Robot& robot = getRobot(robotId);

    if (!robot.isAlive()) {
        throw std::logic_error("Dead robot cannot move");
    }
    if (!robot.canMove()) {
        return MoveResult::BLOCKED;
    }

    MoveResult result = field.moveRobot(robotId, newX, newY);

    if (result == MoveResult::MOVED) {
        field.applyCellStatuses(robot, newX, newY);
        if (robotId == playerId) {
            lastEvent = "You moved.";
        }
    }
    if (result != MoveResult::OCCUPIED) {
        return result;
    }

    std::size_t targetId = field.getRobotAt(newX, newY).value();
    Robot& target = getRobot(targetId);

    const bool friendly = target.getTeam() == robot.getTeam();
    if (robotId == playerId) {
        lastEvent = friendly ? "You healed a friend!" : "You attacked an enemy!";
    } else {
        lastEvent = friendly ? "Friend healed you!" : "Enemy attacked you!";
    }

    robot.interactWith(target);
    if (!friendly) {
        handleRobotDeath(robotId, targetId);
    }
    return result;
}

std::vector<std::size_t> Game::getRobotIds() const {
    std::vector<std::size_t> robotIds;
    robotIds.reserve(robots.size());
    for (const auto& [id, robot] : robots) {
        robotIds.push_back(id);
    }
    std::sort(robotIds.begin(), robotIds.end());
    return robotIds;
}

void Game::processNpcTurns() {
    for (std::size_t id : getRobotIds()) {
        if (status == GameStatus::LOST) {
            return;
        }
        if (id == playerId || !getRobot(id).isAlive()) {
            continue;
        }

        int movementPoints = getRobot(id).getSpeed();

        while (movementPoints > 0) {
            if (status == GameStatus::LOST) {
                return;
            }

            auto npcPosition = field.getRobotPosition(id);
            auto playerPosition = field.getRobotPosition(playerId);

            auto nextStep = pathfinder.findNextStep(field, npcPosition, playerPosition);

            if (!nextStep.has_value()) {
                break;
            }

            int x = nextStep->first;
            int y = nextStep->second;

            int cost = field.getMovementCost(x, y);

            if (cost > movementPoints) {
                break;
            }

            MoveResult result = moveRobot(id, x, y);

            if (result == MoveResult::BLOCKED) {
                break;
            }

            movementPoints -= cost;

            if (result == MoveResult::OCCUPIED) {
                break;
            }
        }
    }
}

GameStatus Game::processPlayerMove(int newX, int newY) {
    if (status != GameStatus::IN_PROGRESS) {
        throw std::logic_error("Game is already finished");
    }

    lastEvent.clear();

    if (!getPlayer().canMove()) {
        lastEvent = "You are slowed and cannot move this turn.";
        return status;
    }
    if (!field.isInside(newX, newY)) {
        lastEvent = "You hit the map boundary!";
        return status;
    }

    int cellMovementCost = field.getMovementCost(newX, newY);

    if (cellMovementCost > movementPointsLeft) {
        lastEvent = "Not enough movement points!";
        return status;
    }

    MoveResult moveResult = moveRobot(playerId, newX, newY);
    if (moveResult == MoveResult::BLOCKED) {
        lastEvent = "You hit the wall!";
        return status;
    }

    movementPointsLeft -= cellMovementCost;

    if (moveResult == MoveResult::MOVED) {
        visibilitySystem.update(field.getRobotPosition(playerId), getPlayer().getVisibilityRange());
    }

    return status;
}

GameStatus Game::finishTurn() {
    if (status != GameStatus::IN_PROGRESS) {
        throw std::logic_error("Game is already finished");
    }

    processNpcTurns();

    if (status == GameStatus::LOST) {
        return status;
    }

    processRobotStatuses();
    if (status != GameStatus::IN_PROGRESS) {
        return status;
    }

    spawnEnemies();

    for (auto& [id, robot] : robots) {
        robot->restoreEnergy(GameConstants::ENERGY_RESTORE);
    }

    turn++;

    movementPointsLeft = getPlayer().getSpeed();

    return status;
}

void Game::processRobotStatuses() {
    for (std::size_t id : getRobotIds()) {
        Robot& robot = getRobot(id);
        auto damageSource = robot.processStatusesAtTurnEnd();
        if (robot.isAlive()) {
            continue;
        }

        lastEvent = id == playerId ? "You were destroyed by a status." : "A robot was destroyed by a status.";
        handleRobotDeath(damageSource, id);
        if (status != GameStatus::IN_PROGRESS) {
            return;
        }
    }
}

int Game::getEnemiesRemaining() const {
    int count = 0;

    for (const auto& [id, robot] : robots) {
        if (robot->getTeam() == Team::ENEMY && robot->isAlive()) {
            count++;
        }
    }

    return count;
}

void Game::makeBarrier(int x, int y) {
    field.setWalkable(x, y, false);
}

void Game::addFactory(int x, int y, int spawnPeriod, int enemyRank) {
    RobotFactory factory(spawnPeriod, enemyRank);

    factories.push_back(factory);
    try {
        field.placeFactory(x, y);
    } catch (...) {
        factories.pop_back();
        throw;
    }
}

bool Game::isFactoryAt(int x, int y) const {
    return field.isFactoryAt(x, y);
}

void Game::spawnEnemies() {
    for (std::size_t factoryId = 0; factoryId < factories.size(); ++factoryId) {
        const RobotFactory& factory = factories[factoryId];

        if (!factory.shouldSpawn(turn)) {
            continue;
        }

        auto [x, y] = field.getFactoryPosition(factoryId);

        int positions[8][2] = {{x - 1, y}, {x - 1, y + 1}, {x + 2, y}, {x + 2, y + 1},
                               {x, y - 1}, {x + 1, y - 1}, {x, y + 2}, {x + 1, y + 2}};

        for (const auto& position : positions) {
            int spawnX = position[0];
            int spawnY = position[1];

            if (!field.isInside(spawnX, spawnY)) {
                continue;
            }

            if (!field.isWalkable(spawnX, spawnY) || field.getRobotAt(spawnX, spawnY).has_value()) {
                continue;
            }

            addRobot(spawnX, spawnY, Team::ENEMY, factory.getEnemyRank());
            lastEvent = "Factory spawned an enemy!";
            break;
        }
    }
}

Robot& Game::getAbilityCaster(std::size_t robotId) {
    return getRobot(robotId);
}

const Robot* Game::findRobotAt(int x, int y) const {
    if (!field.isInside(x, y)) {
        return nullptr;
    }

    auto robotId = field.getRobotAt(x, y);

    if (!robotId.has_value()) {
        return nullptr;
    }

    return &getRobotById(*robotId);
}

std::pair<int, int> Game::getRobotPosition(std::size_t robotId) const {
    return field.getRobotPosition(robotId);
}

bool Game::dealDamage(std::size_t sourceId, int targetX, int targetY, int damage, std::unique_ptr<Status> effect) {
    if (status != GameStatus::IN_PROGRESS || damage <= 0) {
        return false;
    }

    Robot& source = getRobot(sourceId);

    if (!source.isAlive()) {
        return false;
    }

    if (!field.isInside(targetX, targetY)) {
        return false;
    }
    auto targetId = field.getRobotAt(targetX, targetY);
    if (!targetId) {
        return false;
    }

    Robot& target = getRobot(*targetId);

    target.takeDamage(damage);
    if (effect) {
        target.addStatus(std::move(effect));
    }

    handleRobotDeath(sourceId, *targetId);

    return true;
}

bool Game::teleportRobot(std::size_t robotId, int x, int y) {
    if (status != GameStatus::IN_PROGRESS) {
        return false;
    }

    Robot& robot = getRobot(robotId);

    if (!robot.canMove()) {
        return false;
    }

    if (!field.teleportRobot(robotId, x, y)) {
        return false;
    }
    field.applyCellStatuses(robot, x, y);

    if (robotId == playerId) {
        visibilitySystem.update(field.getRobotPosition(playerId), getPlayer().getVisibilityRange());
    }

    return true;
}

bool Game::usePlayerAbility(std::size_t abilityIndex, int targetX, int targetY) {
    if (status != GameStatus::IN_PROGRESS) {
        return false;
    }

    lastEvent.clear();
    if (!useAbility(playerId, abilityIndex, targetX, targetY)) {
        if (lastEvent.empty()) {
            lastEvent = "Cannot use ability. Check the target and your energy.";
        }
        return false;
    }

    if (lastEvent.empty()) {
        lastEvent = std::string("Used ") + getPlayer().getAbility(abilityIndex).getName() + ".";
    }
    return true;
}

int Game::getPendingRankRewards() const {
    return getPlayer().getRank() - 1 - rankRewardsUsed;
}

bool Game::usePlayerItem(std::size_t itemIndex) {
    if (status != GameStatus::IN_PROGRESS || !getPlayer().isAlive()) {
        return false;
    }

    Robot& player = getRobot(playerId);
    Inventory& inventory = player.getInventory();
    if (itemIndex >= inventory.getItemCount()) {
        lastEvent = "This inventory slot is empty.";
        return false;
    }

    std::string itemName = inventory.getItem(itemIndex).getName();
    if (!inventory.useItem(itemIndex, player)) {
        lastEvent = "Cannot use " + itemName + " now. The item remains in your inventory.";
        return false;
    }
    lastEvent = "Used " + itemName + ".";
    return true;
}

bool Game::learnPlayerAbility(std::unique_ptr<Ability> ability) {
    if (status == GameStatus::LOST || !getPlayer().isAlive() || getPendingRankRewards() <= 0 || !ability) {
        return false;
    }

    Robot& player = getRobot(playerId);
    if (player.hasAbility(ability->getType())) {
        return false;
    }

    player.addAbility(std::move(ability));
    ++rankRewardsUsed;
    return true;
}

bool Game::upgradePlayerAbility(std::size_t abilityIndex) {
    if (status == GameStatus::LOST || !getPlayer().isAlive() || getPendingRankRewards() <= 0) {
        return false;
    }

    Robot& player = getRobot(playerId);
    if (abilityIndex >= player.getAbilityCount()) {
        return false;
    }

    Ability& ability = player.getAbility(abilityIndex);
    if (!ability.canUpgrade()) {
        return false;
    }

    ability.upgrade();
    ++rankRewardsUsed;
    return true;
}

bool Game::useAbility(std::size_t robotId, std::size_t abilityIndex, int targetX, int targetY) {
    if (status != GameStatus::IN_PROGRESS) {
        return false;
    }

    Robot& caster = getRobot(robotId);

    if (!caster.isAlive() || abilityIndex >= caster.getAbilityCount()) {
        return false;
    }
    if (!caster.tryUseAbility()) {
        lastEvent = "Overload blocked the ability. The overload has been removed.";
        return false;
    }

    Ability& ability = caster.getAbility(abilityIndex);

    int cost = ability.getEnergyCost();

    if (cost < 0 || caster.getEnergy() < cost) {
        return false;
    }

    AbilityContext context(*this, robotId);

    if (!ability.apply(context, targetX, targetY)) {
        return false;
    }

    return caster.spendEnergy(cost);
}

bool Game::isVisible(int x, int y) const {
    return visibilitySystem.isVisible(x, y);
}

bool Game::isDiscovered(int x, int y) const {
    return visibilitySystem.isDiscovered(x, y);
}

void Game::makeCellSlow(int x, int y) {
    field.setMovementCost(x, y, 2);
}

void Game::generateCellStatuses(std::optional<int> cellCount) {
    field.generateStatuses(cellCount);
}

void Game::addCellStatus(int x, int y, std::unique_ptr<Status> status) {
    field.addCellStatus(x, y, std::move(status));
}
