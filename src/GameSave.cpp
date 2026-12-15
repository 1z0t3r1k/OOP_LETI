#include "GameSave.h"

#include "AreaAttack.h"
#include "AttackBoost.h"
#include "Burning.h"
#include "GameConstants.h"
#include "Heal.h"
#include "ItemPickup.h"
#include "Overload.h"
#include "RangedAttack.h"
#include "Shield.h"
#include "Slow.h"
#include "Teleport.h"

#include <fstream>
#include <iomanip>
#include <limits>
#include <utility>
#include <stdexcept>

GameSave::GameSave(std::filesystem::path path)
    : path(std::move(path)) {
}

void GameSave::require(bool valid) const {
    if (!valid) {
        throw std::runtime_error("Invalid save file.");
    }
}

void GameSave::save(const Game& game, GameMode mode, int level, unsigned seed) const {
    if (game.getStatus() != GameStatus::IN_PROGRESS) {
        throw std::runtime_error("Only an active level can be saved.");
    }

    auto temporaryPath = path;
    temporaryPath += ".tmp";
    try {
        std::ofstream out(temporaryPath);
        if (!out) {
            throw std::runtime_error("Cannot open the save file for writing.");
        }
        out << "ROBOT_ARENA 1\n" << static_cast<int>(mode) << ' ' << level << ' ' << seed << '\n';
        writeGame(out, game);
        out.close();
        if (!out) {
            throw std::runtime_error("Could not write the save file.");
        }
        std::filesystem::rename(temporaryPath, path);
    } catch (...) {
        std::error_code error;
        std::filesystem::remove(temporaryPath, error);
        throw;
    }
}

SavedGame GameSave::load() const {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open the save file.");
    }

    std::string format;
    int version, mode, level;
    long long seed;
    require(static_cast<bool>(in >> format >> version >> mode >> level >> seed));
    require(format == "ROBOT_ARENA" && version == 1 && mode >= static_cast<int>(GameMode::FIXED) &&
            mode <= static_cast<int>(GameMode::ENDLESS) && level > 0 &&
            level < std::numeric_limits<int>::max() / GameConstants::INITIAL_XP_THRESHOLD &&
            std::in_range<unsigned>(seed));
    require(mode != static_cast<int>(GameMode::RANDOM) || level <= GameConstants::RANDOM_LEVEL_COUNT);

    Game game = readGame(in);
    in >> std::ws;
    require(in.eof() && !in.bad());
    return {static_cast<GameMode>(mode), level, static_cast<unsigned>(seed), std::move(game)};
}

void GameSave::writeGame(std::ostream& out, const Game& game) const {
    const GameField& field = game.field;
    out << field.getWidth() << ' ' << field.getHeight() << ' ' << game.turn << ' ' << game.movementPointsLeft << ' '
        << game.rankRewardsUsed << ' ' << game.nextRobotId << '\n'
        << std::quoted(game.lastEvent) << '\n';

    for (int y = 0; y < field.getHeight(); ++y) {
        for (int x = 0; x < field.getWidth(); ++x) {
            bool walkable = field.isWalkable(x, y) || field.isFactoryAt(x, y);
            std::size_t count = field.getCellStatusCount(x, y);
            out << walkable << ' ' << field.getMovementCost(x, y) << ' ' << game.isDiscovered(x, y) << ' ' << count
                << '\n';
            for (std::size_t i = 0; i < count; ++i) {
                writeStatus(out, field.getCellStatus(x, y, i));
            }
        }
    }

    out << game.factories.size() << '\n';
    for (std::size_t i = 0; i < game.factories.size(); ++i) {
        const RobotFactory& factory = game.factories[i];
        auto [x, y] = field.getFactoryPosition(i);
        out << x << ' ' << y << ' ' << factory.getSpawnPeriod() << ' ' << factory.getEnemyRank() << '\n';
    }

    out << game.robots.size() << '\n';
    for (std::size_t id : game.getRobotIds()) {
        auto [x, y] = field.getRobotPosition(id);
        out << id << ' ' << x << ' ' << y << '\n';
        writeRobot(out, game.getRobotById(id));
    }
}

Game GameSave::readGame(std::istream& in) const {
    int width, height, turn, movementPoints, rewardsUsed;
    long long nextRobotId;
    std::string lastEvent;
    require(static_cast<bool>(in >> width >> height >> turn >> movementPoints >> rewardsUsed >> nextRobotId >>
                              std::quoted(lastEvent)));
    require(width >= GameConstants::MIN_FIELD_SIZE && width <= GameConstants::MAX_FIELD_SIZE &&
            height >= GameConstants::MIN_FIELD_SIZE && height <= GameConstants::MAX_FIELD_SIZE && turn > 0 &&
            movementPoints >= 0 && rewardsUsed >= 0 && nextRobotId > 0 && std::in_range<std::size_t>(nextRobotId));

    Game game{GameField(width, height)};
    GameField& field = game.field;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            bool walkable, discovered;
            int movementCost, count;
            require(static_cast<bool>(in >> walkable >> movementCost >> discovered >> count));
            require(movementCost > 0 && count >= 0 && count <= 2 && (walkable || count == 0));
            field.setMovementCost(x, y, movementCost);
            field.setWalkable(x, y, walkable);
            game.visibilitySystem.discovered[y][x] = discovered;
            for (int i = 0; i < count; ++i) {
                field.addCellStatus(x, y, readStatus(in));
            }
        }
    }

    int factoryCount;
    require(static_cast<bool>(in >> factoryCount) && factoryCount >= 0 && factoryCount <= width * height / 4);
    for (int i = 0; i < factoryCount; ++i) {
        int x, y, period, rank;
        require(static_cast<bool>(in >> x >> y >> period >> rank));
        require(x >= 0 && x < width - 1 && y >= 0 && y < height - 1 && period > 0 && rank > 0 &&
                rank <= std::numeric_limits<int>::max() / GameConstants::INITIAL_XP_THRESHOLD);
        for (int dy = 0; dy < 2; ++dy) {
            for (int dx = 0; dx < 2; ++dx) {
                require(field.isWalkable(x + dx, y + dy) && field.getCellStatusCount(x + dx, y + dy) == 0);
            }
        }
        game.addFactory(x, y, period, rank);
    }

    int robotCount;
    require(static_cast<bool>(in >> robotCount) && robotCount >= 2 && robotCount <= width * height);
    for (int i = 0; i < robotCount; ++i) {
        long long number;
        int x, y;
        require(static_cast<bool>(in >> number >> x >> y));
        require(number >= 0 && number < nextRobotId && x >= 0 && x < width && y >= 0 && y < height);
        auto id = static_cast<std::size_t>(number);
        require(!game.robots.contains(id) && field.isWalkable(x, y) && !field.getRobotAt(x, y));
        auto robot = readRobot(in, id == game.playerId);
        field.placeRobot(id, x, y);
        game.robots.emplace(id, std::move(robot));
    }
    require(game.robots.contains(game.playerId) && game.getEnemiesRemaining() > 0);

    const Robot& player = game.getPlayer();
    require(movementPoints <= player.getSpeed() && rewardsUsed < player.getRank());
    game.turn = turn;
    game.movementPointsLeft = movementPoints;
    game.rankRewardsUsed = rewardsUsed;
    game.nextRobotId = static_cast<std::size_t>(nextRobotId);
    game.lastEvent = std::move(lastEvent);
    game.visibilitySystem.update(field.getRobotPosition(game.playerId), player.getVisibilityRange());
    return game;
}

void GameSave::writeRobot(std::ostream& out, const Robot& robot) const {
    out << static_cast<int>(robot.team) << ' ' << robot.health << ' ' << robot.maxHealth << ' ' << robot.attack << ' '
        << robot.energy << ' ' << robot.maxEnergy << ' ' << robot.experience << ' ' << robot.experienceToNextRank << ' '
        << robot.rank << '\n';

    out << robot.getAbilityCount() << '\n';
    for (std::size_t i = 0; i < robot.getAbilityCount(); ++i) {
        writeAbility(out, robot.getAbility(i));
    }
    out << robot.getStatusCount() << '\n';
    for (std::size_t i = 0; i < robot.getStatusCount(); ++i) {
        writeStatus(out, robot.getStatus(i));
    }
    if (robot.hasInventory()) {
        const Inventory& inventory = robot.getInventory();
        out << inventory.getItemCount() << '\n';
        for (std::size_t i = 0; i < inventory.getItemCount(); ++i) {
            out << static_cast<int>(inventory.getItem(i).getType()) << '\n';
        }
    }
}

std::unique_ptr<Robot> GameSave::readRobot(std::istream& in, bool isPlayer) const {
    int team, health, maxHealth, attack, energy, maxEnergy, experience, threshold, rank;
    require(static_cast<bool>(in >> team >> health >> maxHealth >> attack >> energy >> maxEnergy >> experience >>
                              threshold >> rank));
    require((team == static_cast<int>(Team::PLAYER) || team == static_cast<int>(Team::ENEMY)) &&
            (!isPlayer || team == static_cast<int>(Team::PLAYER)) && health > 0 && health <= maxHealth && attack > 0 &&
            energy >= 0 && energy <= maxEnergy && experience >= 0 && experience < threshold && rank > 0);
    auto robot = std::make_unique<Robot>(maxHealth, attack, maxEnergy, threshold, static_cast<Team>(team), isPlayer);
    robot->health = health;
    robot->energy = energy;
    robot->experience = experience;
    robot->rank = rank;

    int abilityCount;
    require(static_cast<bool>(in >> abilityCount) && abilityCount >= 0 && abilityCount <= 4);
    for (int i = 0; i < abilityCount; ++i) {
        auto ability = readAbility(in);
        require(!robot->hasAbility(ability->getType()));
        robot->addAbility(std::move(ability));
    }

    int statusCount;
    require(static_cast<bool>(in >> statusCount) && statusCount >= 0 && statusCount <= 5);
    for (int i = 0; i < statusCount; ++i) {
        auto status = readStatus(in);
        require(status->getType() != StatusType::ITEM_PICKUP);
        for (const auto& active : robot->statuses) {
            require(active->getType() != status->getType());
        }
        robot->statuses.push_back(std::move(status));
    }

    if (isPlayer) {
        int itemCount;
        require(static_cast<bool>(in >> itemCount) && itemCount >= 0);
        for (int i = 0; i < itemCount; ++i) {
            int type;
            require(static_cast<bool>(in >> type) && type >= static_cast<int>(ItemType::HEALTH) &&
                    type <= static_cast<int>(ItemType::ATTACK));
            robot->getInventory().addItem(Item::create(static_cast<ItemType>(type)));
        }
    }
    return robot;
}

void GameSave::writeAbility(std::ostream& out, const Ability& ability) const {
    out << static_cast<int>(ability.getType()) << ' ';
    switch (ability.getType()) {
        case AbilityType::AREA_ATTACK:
            out << dynamic_cast<const AreaAttack&>(ability).range;
            break;
        case AbilityType::RANGED_ATTACK:
            out << dynamic_cast<const RangedAttack&>(ability).damage;
            break;
        case AbilityType::HEAL:
            out << dynamic_cast<const Heal&>(ability).healingAmount;
            break;
        case AbilityType::TELEPORT:
            out << ability.getEnergyCost();
            break;
    }
    out << '\n';
}

std::unique_ptr<Ability> GameSave::readAbility(std::istream& in) const {
    using namespace GameConstants;
    int type, value;
    require(static_cast<bool>(in >> type >> value));
    switch (static_cast<AbilityType>(type)) {
        case AbilityType::AREA_ATTACK: {
            require(value >= AREA_ATTACK_RANGE && (value - AREA_ATTACK_RANGE) % AREA_ATTACK_UPGRADE_RANGE == 0);
            auto ability = std::make_unique<AreaAttack>();
            ability->range = value;
            return ability;
        }
        case AbilityType::RANGED_ATTACK: {
            require(value >= RANGED_ATTACK_DAMAGE &&
                    (value - RANGED_ATTACK_DAMAGE) % RANGED_ATTACK_UPGRADE_DAMAGE == 0);
            auto ability = std::make_unique<RangedAttack>();
            ability->damage = value;
            return ability;
        }
        case AbilityType::HEAL: {
            require(value >= ABILITY_HEAL_AMOUNT && (value - ABILITY_HEAL_AMOUNT) % HEAL_UPGRADE_AMOUNT == 0);
            auto ability = std::make_unique<Heal>();
            ability->healingAmount = value;
            return ability;
        }
        case AbilityType::TELEPORT: {
            require(value >= TELEPORT_MIN_ENERGY_COST && value <= TELEPORT_ENERGY_COST &&
                    (value == TELEPORT_MIN_ENERGY_COST ||
                     (TELEPORT_ENERGY_COST - value) % TELEPORT_UPGRADE_ENERGY_REDUCTION == 0));
            auto ability = std::make_unique<Teleport>();
            ability->energyCost = value;
            return ability;
        }
    }
    throw std::runtime_error("Unknown ability in the save file.");
}

void GameSave::writeStatus(std::ostream& out, const Status& status) const {
    out << static_cast<int>(status.getType()) << ' ' << status.getValue();
    switch (status.getType()) {
        case StatusType::BURNING:
            if (auto source = status.getDamageSource()) {
                out << ' ' << *source;
            } else {
                out << " -1";
            }
            break;
        case StatusType::ITEM_PICKUP:
            out << ' ' << static_cast<int>(dynamic_cast<const ItemPickup&>(status).getItemType());
            break;
        case StatusType::ATTACK_BOOST:
            out << ' ' << status.getAttackBonus();
            break;
        default:
            break;
    }
    out << '\n';
}

std::unique_ptr<Status> GameSave::readStatus(std::istream& in) const {
    int type, value;
    require(static_cast<bool>(in >> type >> value) && value > 0);
    switch (static_cast<StatusType>(type)) {
        case StatusType::SLOW:
            return std::make_unique<Slow>(value);
        case StatusType::OVERLOAD:
            require(value == 1);
            return std::make_unique<Overload>();
        case StatusType::BURNING: {
            long long source;
            require(static_cast<bool>(in >> source) && (source == -1 || std::in_range<std::size_t>(source)));
            std::optional<std::size_t> sourceId;
            if (source != -1) {
                sourceId = static_cast<std::size_t>(source);
            }
            return std::make_unique<Burning>(value, sourceId);
        }
        case StatusType::SHIELD:
            return std::make_unique<Shield>(value);
        case StatusType::ITEM_PICKUP: {
            int item;
            require(value == 1 && static_cast<bool>(in >> item) && item >= static_cast<int>(ItemType::HEALTH) &&
                    item <= static_cast<int>(ItemType::ATTACK));
            return std::make_unique<ItemPickup>(static_cast<ItemType>(item));
        }
        case StatusType::ATTACK_BOOST: {
            int bonus;
            require(static_cast<bool>(in >> bonus) && bonus > 0);
            return std::make_unique<AttackBoost>(bonus, value);
        }
    }
    throw std::runtime_error("Unknown status in the save file.");
}
