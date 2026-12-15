#include "AbilityContext.h"
#include "AbilityWorld.h"
#include "AreaAttack.h"
#include "Campaign.h"
#include "ConsoleInput.h"
#include "FixedLevels.h"
#include "FilePalette.h"
#include "RandomLevels.h"
#include "Game.h"
#include "GameSave.h"
#include "GameConstants.h"
#include "Heal.h"
#include "RangedAttack.h"
#include "Renderer.h"
#include "Teleport.h"
#include "Burning.h"
#include "Overload.h"
#include "Shield.h"
#include "Slow.h"
#include "AttackItem.h"
#include "EnergyItem.h"
#include "HealthItem.h"
#include "ItemPickup.h"

#include <algorithm>
#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {
    void check(bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    }

    const Status* findStatus(const Robot& robot, StatusType type) {
        for (std::size_t i = 0; i < robot.getStatusCount(); ++i) {
            if (robot.getStatus(i).getType() == type) {
                return &robot.getStatus(i);
            }
        }
        return nullptr;
    }

    std::string renderedBoard(std::string screen, int width) {
        std::size_t position = screen.find("\x1b[");
        while (position != std::string::npos) {
            std::size_t end = screen.find('m', position);
            check(end != std::string::npos, "Unterminated color sequence");
            screen.erase(position, end - position + 1);
            position = screen.find("\x1b[", position);
        }
        std::string border = "+" + std::string(width, '-') + "+\n";
        std::size_t begin = screen.find(border);
        check(begin != std::string::npos, "Missing board border");
        std::size_t end = screen.find(border, begin + border.size());
        check(end != std::string::npos, "Missing closing board border");
        return screen.substr(begin, end + border.size() - begin);
    }

    template<class E, class F>
    void expectThrow(F action) {
        try { action(); }
        catch (const E&) { return; }
        throw std::runtime_error("Expected exception was not thrown");
    }

    class TrackedAbility final : public Ability {
        int& destroyed;
    public:
        explicit TrackedAbility(int& destroyed) : destroyed(destroyed) {}
        ~TrackedAbility() override { ++destroyed; }
        const char* getName() const override { return "test lifetime"; }
        AbilityType getType() const override { return AbilityType::HEAL; }
        int getEnergyCost() const override { return 0; }
        bool requiresTarget() const override { return false; }
        bool apply(AbilityContext&, int, int) override { return false; }
        void upgrade() override {}
        bool canUpgrade() const override { return false; }
    };

    class SelfDamageAbility final : public Ability {
    public:
        const char* getName() const override { return "test self damage"; }
        AbilityType getType() const override { return AbilityType::RANGED_ATTACK; }
        int getEnergyCost() const override { return 5; }
        bool requiresTarget() const override { return false; }
        bool apply(AbilityContext& context, int, int) override {
            auto [x, y] = context.getCasterPosition();
            return context.dealDamage(x, y, INT_MAX);
        }
        void upgrade() override {}
        bool canUpgrade() const override { return false; }
    };

    void stableIdsAndDeath() {
        int destroyed = 0;
        Game game(30, 30);
        AbilityWorld& world = game;
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(20, 20, Team::ENEMY);
        world.getAbilityCaster(1).addAbility(std::make_unique<TrackedAbility>(destroyed));
        const Robot* survivor = &game.getRobotById(2);
        const Robot* player = &game.getPlayer();
        for (int i = 0; i < 3; ++i)
            check(game.processPlayerMove(2, 1) == GameStatus::IN_PROGRESS, "Melee status");
        check(destroyed == 1, "Dead NPC was not destroyed");
        expectThrow<std::out_of_range>([&] { game.getRobotById(1); });
        check(!game.getField().getRobotAt(2, 1), "Dead NPC is still placed");
        check(game.getPlayer().getExperience() == GameConstants::XP_PER_KILL, "Melee XP");
        check(game.getMovementPointsLeft() == 0, "Attack movement cost");
        check(!world.dealDamage(0, 2, 1, 20), "Damage to removed victim");
        check(game.getPlayer().getExperience() == GameConstants::XP_PER_KILL, "Repeated XP");
        for (int x = 0; x < 30; ++x) game.addRobot(x, 29, Team::ENEMY);
        check(game.getField().getRobotAt(0, 29).value() == 3, "Reused robot ID");
        check(&game.getRobotById(2) == survivor && &game.getPlayer() == player, "Live reference moved");
        expectThrow<std::invalid_argument>([&] { game.addRobot(1, 1, Team::ENEMY); });
        game.addRobot(0, 28, Team::PLAYER);
        check(game.getField().getRobotAt(0, 28).value() == 33, "Failed placement changed ID counter");
        check(game.getEnemiesRemaining() == 31, "Failed placement left a ghost enemy");
    }

    void damageAndVictory() {
        Game game(10, 10);
        AbilityWorld& world = game;
        game.addRobot(2, 1, Team::ENEMY);
        check(!world.dealDamage(0, -1, 0, 10), "Outside damage");
        check(!world.dealDamage(0, 3, 3, 10), "Empty target damage");
        check(!world.dealDamage(0, 2, 1, 0), "Zero damage");
        expectThrow<std::out_of_range>([&] { world.dealDamage(999, 2, 1, 10); });
        check(world.dealDamage(0, 2, 1, 30), "Nonlethal damage");
        check(game.getRobotById(1).getHealth() == 20, "Damage amount changed");
        check(game.getPlayer().getExperience() == 0, "XP before death");
        check(world.dealDamage(0, 2, 1, 30), "Lethal damage");
        check(game.getEnemiesRemaining() == 0, "Victory count");
        check(game.getPlayer().getExperience() == 25, "Damage XP");
        check(!world.dealDamage(0, 2, 1, 30), "Damage after victory");
        expectThrow<std::logic_error>([&] { game.finishTurn(); });

        Game melee(10, 10);
        melee.addRobot(2, 1, Team::ENEMY);
        melee.processPlayerMove(2, 1);
        melee.processPlayerMove(2, 1);
        check(melee.processPlayerMove(2, 1) == GameStatus::WON, "Melee victory");
    }

    void defeatAndCasterLifetime() {
        Game game(10, 10);
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(1, 2, Team::ENEMY);
        auto& player = static_cast<AbilityWorld&>(game).getAbilityCaster(0);
        player.takeDamage(90);
        check(game.finishTurn() == GameStatus::LOST, "Defeat on enemy turn");
        check(!game.getPlayer().isAlive(), "Final player state unavailable");
        check(!game.getField().getRobotAt(1, 1), "Dead player still placed");
        expectThrow<std::out_of_range>([&] { game.getRobotById(0); });
        check(game.getTurn() == 1, "Turn advanced after defeat");
        check(Renderer().render(game).find("0/100") != std::string::npos, "Final screen failed");

        Game self(10, 10);
        static_cast<AbilityWorld&>(self).getAbilityCaster(0).addAbility(std::make_unique<SelfDamageAbility>());
        check(self.usePlayerAbility(0, 0, 0), "Self damage application");
        check(!self.getPlayer().isAlive(), "Self damage defeat");
        check(self.getPlayer().getEnergy() == 45, "Caster lifetime or energy charge");
        check(!self.usePlayerAbility(0, 0, 0), "Ability after defeat");
    }

    void originalOrderAndAllies() {
        Game game(10, 10);
        AbilityWorld& world = game;
        game.addRobot(9, 9, Team::ENEMY);
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(1, 2, Team::PLAYER);
        check(world.dealDamage(0, 9, 9, 100), "Prepare ID hole");
        world.getAbilityCaster(0).takeDamage(5);
        check(game.finishTurn() == GameStatus::IN_PROGRESS, "Ordered enemy turn");
        check(game.getField().getRobotPosition(2) == std::pair<int,int>{2,1}, "First NPC order");
        check(game.getField().getRobotPosition(3) == std::pair<int,int>{1,2}, "Second NPC order");
        check(game.getPlayer().getHealth() == 95, "Attack/heal order changed (reversed order gives 90 HP)");

        Game allies(10, 10);
        AbilityWorld& allyWorld = allies;
        allies.addRobot(3, 1, Team::PLAYER);
        allyWorld.getAbilityCaster(0).takeDamage(20);
        check(allies.getEnemiesRemaining() == 0, "An ally must not count as an enemy");
        check(allies.finishTurn() == GameStatus::IN_PROGRESS, "Original ally game status changed");
        check(allies.getPlayer().getHealth() == 90, "Ally movement/healing changed");
        check(allies.getField().getRobotPosition(1) == std::pair<int,int>{2,1}, "Ally did not move");
        check(allyWorld.dealDamage(0, 2, 1, 100), "Ally removal");
        check(allies.getPlayer().getExperience() == 0, "XP for friendly kill");
    }

    void factories() {
        for (int w = 5; w <= 30; ++w) {
            for (int h = 5; h <= 30; ++h) {
                Game game(w, h);
                AbilityWorld& world = game;
                game.addRobot(0, 0, Team::ENEMY);
                game.makeBarrier(0, 1);
                game.makeBarrier(1, 0);
                game.makeBarrier(2, 1); game.makeBarrier(2, 2); game.makeBarrier(2, 3);
                game.addFactory(w - 2, h - 2, 3);
                check(game.finishTurn() == GameStatus::IN_PROGRESS, "Factory turn 1");
                check(game.getEnemiesRemaining() == 1, "Factory spawned early");
                game.finishTurn(); game.finishTurn();
                auto [x,y] = game.getField().getRobotPosition(2);
                check(game.getRobotById(2).getTeam() == Team::ENEMY, "Factory spawn");
                check(game.getRobotById(2).getHealth() == 50, "Factory balance");
                const Robot& spawned = game.getRobotById(2);
                check(spawned.getAbilityCount() == 1, "Factory enemy ability count");
                const Ability& ability = spawned.getAbility(0);
                check(dynamic_cast<const Heal*>(&ability) || dynamic_cast<const Teleport*>(&ability),
                      "Factory enemy has an invalid ability");
                const int expectedY = (w == 5 && h == 5) ? h - 1 : h - 2;
                check(std::pair<int,int>{x,y} == std::pair<int,int>{w - 3,expectedY}, "Spawn order or birth turn changed");
                check(world.dealDamage(0, x, y, 100), "Factory NPC death");
                game.finishTurn(); game.finishTurn(); game.finishTurn();
                check(game.getRobotById(3).isAlive(), "Factory reused deleted ID");
                expectThrow<std::out_of_range>([&] { game.getRobotById(2); });
            }
        }
        Game blocked(5, 5);
        blocked.addRobot(0, 0, Team::ENEMY);
        blocked.addFactory(3, 3, 1);
        blocked.makeBarrier(2, 3); blocked.makeBarrier(2, 4);
        blocked.makeBarrier(3, 2); blocked.makeBarrier(4, 2);
        blocked.finishTurn();
        check(blocked.getEnemiesRemaining() == 1, "Blocked factory spawned");
        expectThrow<std::invalid_argument>([&] { blocked.addFactory(3,3,1); });
        blocked.finishTurn();
    }

    void movementAndVisibility() {
        Game game(-1, 999);
        check(game.getField().getWidth() == 5 && game.getField().getHeight() == 30, "Dimensions changed");
        game.addRobot(4, 29, Team::ENEMY);
        game.makeBarrier(1, 2);
        check(game.processPlayerMove(1, 2) == GameStatus::IN_PROGRESS, "Wall result");
        check(game.getMovementPointsLeft() == 3, "Wall consumed movement");
        game.processPlayerMove(INT_MIN, INT_MAX);
        check(game.getMovementPointsLeft() == 3, "Boundary consumed movement");
        game.makeCellSlow(2, 1);
        game.processPlayerMove(2, 1);
        check(game.getMovementPointsLeft() == 1, "Slow cell cost");
        game.makeCellSlow(3, 1);
        game.processPlayerMove(3, 1);
        check(game.getMovementPointsLeft() == 1, "Insufficient movement cost");
        check(game.isVisible(4, 1), "Movement visibility");
        check(!static_cast<AbilityWorld&>(game).teleportRobot(0, 1, 2), "Teleport through wall");
        check(static_cast<AbilityWorld&>(game).teleportRobot(0, 4, 10), "Existing teleport failed");
        check(!game.isVisible(0, 0) && game.isDiscovered(0, 0), "Teleport discovery");
    }

    void abilities() {
        static_assert(std::is_convertible_v<RangedAttack*, Ability*>);
        Game game(10, 10);
        AbilityWorld& world = game;
        Robot& player = world.getAbilityCaster(0);
        player.addAbility(std::make_unique<Heal>());
        player.addAbility(std::make_unique<RangedAttack>());
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(9, 9, Team::ENEMY);
        game.addRobot(1, 2, Team::PLAYER);
        check(game.usePlayerAbility(0, 999, 999), "Heal at full health must create a shield");
        check(player.getEnergy() == 35 && findStatus(player, StatusType::SHIELD)->getValue() == 20,
              "Full-health heal shield/cost");
        player.takeDamage(20);
        player.restoreEnergy(15);
        player.takeDamage(50);
        check(game.usePlayerAbility(0, 999, 999), "Self heal incorrectly uses target");
        check(player.getHealth() == 70 && player.getEnergy() == 35, "Heal constants/cost");
        player.getAbility(0).upgrade();
        check(game.usePlayerAbility(0, 0, 0), "Upgraded heal");
        check(player.getHealth() == 100 && player.getEnergy() == 20, "Heal upgrade");
        check(!game.usePlayerAbility(1, 1, 2), "Ranged friendly fire");
        check(!game.usePlayerAbility(1, 1, 1), "Ranged self attack");
        check(!game.usePlayerAbility(1, 9, 9), "Ranged range");
        check(!game.usePlayerAbility(1, INT_MIN, INT_MAX), "Ranged extreme coordinates");
        check(!game.usePlayerAbility(1, 3, 3), "Ranged empty target");
        check(!game.usePlayerAbility(99, 2, 1), "Invalid ability index");
        check(player.getEnergy() == 20, "Failed ranged spent energy");
        check(game.usePlayerAbility(1, 2, 1), "Ranged attack");
        check(game.getRobotById(1).getHealth() == 20 && player.getEnergy() == 5, "Ranged damage/cost");
        check(!game.usePlayerAbility(1, 2, 1), "Insufficient energy attack");
        check(game.getRobotById(1).getHealth() == 20, "Damage despite insufficient energy");
        player.restoreEnergy(50);
        check(game.usePlayerAbility(1, 2, 1), "Ranged kill");
        expectThrow<std::out_of_range>([&] { game.getRobotById(1); });
        check(player.getExperience() == 25 && player.getEnergy() == 35, "Ranged kill XP/energy");
        check(!game.usePlayerAbility(1, 2, 1), "Repeated ranged kill");
        check(player.getExperience() == 25, "Repeated ranged XP");

        game.addRobot(2,1,Team::ENEMY);
        player.restoreEnergy(50);
        player.getAbility(1).upgrade();
        check(game.usePlayerAbility(1,2,1), "Upgraded ranged attack");
        check(game.getRobotById(4).getHealth() == 10, "Ranged upgrade amount");

        Game ranks(10,10);
        AbilityWorld& rankWorld = ranks;
        ranks.addRobot(9,9,Team::ENEMY);
        for (int i = 0; i < 4; ++i) {
            ranks.addRobot(2,1,Team::ENEMY);
            check(rankWorld.dealDamage(0,2,1,100), "XP kill");
        }
        check(ranks.getPlayer().getRank() == 2 && ranks.getPlayer().getExperience() == 0,
              "Death handler did not award exactly one XP reward per kill");

        Game last(10,10);
        AbilityWorld& lastWorld = last;
        lastWorld.getAbilityCaster(0).addAbility(std::make_unique<RangedAttack>());
        last.addRobot(2,1,Team::ENEMY);
        check(last.usePlayerAbility(0,2,1) && last.usePlayerAbility(0,2,1), "Ability victory");
        check(!last.usePlayerAbility(0,2,1), "Ability after victory");
        expectThrow<std::logic_error>([&] { last.finishTurn(); });
    }

    void numericLimitsAndExperience() {
        Robot robot(INT_MAX, 1, INT_MAX, 100, Team::PLAYER);
        robot.takeDamage(20); robot.heal(INT_MAX);
        check(robot.getHealth() == INT_MAX, "Healing overflow");
        robot.restoreEnergy(INT_MAX);
        check(robot.getEnergy() == INT_MAX, "Energy overflow");
        Robot normal(100,20,50,100,Team::PLAYER);
        normal.takeDamage(50);
        normal.gainExperience(225);
        check(normal.getRank() == 3 && normal.getExperience() == 25, "Rank formula changed");
        check(normal.getHealth() == 120 && normal.getAttack() == 24 && normal.getMaxEnergy() == 60,
              "Rank bonuses changed");
        check(normal.getEnergy() == 50, "Rank unexpectedly restored energy");
        normal.takeDamage(INT_MAX);
        normal.heal(INT_MAX);
        check(!normal.isAlive(), "Dead robot revived");
        expectThrow<std::invalid_argument>([&] { normal.addAbility(nullptr); });
    }

    void areaAttack() {
        Game game(10, 10, std::make_unique<AreaAttack>());
        check(game.getPlayer().getAbilityCount() == 1 && !game.getPlayer().getAbility(0).requiresTarget(),
              "Area attack starting choice");
        game.addRobot(1, 0, Team::ENEMY);
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(0, 1, Team::PLAYER);
        game.addRobot(2, 2, Team::ENEMY);
        check(game.getRobotById(3).getAbilityCount() == 0, "Ally received an enemy ability");

        for (int i = 0; i < 3; ++i) {
            check(game.usePlayerAbility(0, 9, 9), "Area attack should be centered on caster");
            if (i < 2) {
                int health = GameConstants::ENEMY_HEALTH - (i + 1) * GameConstants::AREA_ATTACK_DAMAGE;
                check(game.getRobotById(1).getHealth() == health && game.getRobotById(2).getHealth() == health &&
                      game.getRobotById(3).getHealth() == health, "Area attack missed a neighbor");
            }
        }
        check(game.getPlayer().getHealth() == GameConstants::PLAYER_HEALTH, "Area attack hit caster");
        check(game.getRobotById(4).getHealth() == GameConstants::ENEMY_HEALTH, "Area attack hit diagonal");
        check(!game.getField().getRobotAt(1, 0) && !game.getField().getRobotAt(2, 1) &&
              !game.getField().getRobotAt(0, 1), "Area attack left defeated robots on field");
        check(game.getPlayer().getExperience() == 2 * GameConstants::XP_PER_KILL, "Area attack XP per enemy");
        check(game.getPlayer().getEnergy() == GameConstants::PLAYER_ENERGY - 3 * GameConstants::AREA_ATTACK_ENERGY_COST,
              "Area attack must charge once per use");
        check(game.getTurn() == 1 && game.getMovementPointsLeft() == GameConstants::PLAYER_SPEED,
              "Area attack advanced turn or consumed movement");

        Game empty(10, 10, std::make_unique<AreaAttack>());
        empty.addRobot(9, 9, Team::ENEMY);
        check(!empty.usePlayerAbility(0, 1, 1) && empty.getPlayer().getEnergy() == GameConstants::PLAYER_ENERGY,
              "Empty area attack consumed energy");

        Game last(10, 10, std::make_unique<AreaAttack>());
        last.addRobot(1, 0, Team::ENEMY);
        last.addRobot(2, 1, Team::ENEMY);
        for (int i = 0; i < 3; ++i) check(last.usePlayerAbility(0, 0, 0), "Area attack victory");
        check(last.getStatus() == GameStatus::WON && last.getPlayer().getExperience() == 50,
              "Area attack did not resolve victory after both kills");
    }

    void teleportAbility() {
        Game game(10, 10, std::make_unique<Teleport>());
        check(game.getPlayer().getAbilityCount() == 1 && game.getPlayer().getAbility(0).requiresTarget(),
              "Teleport starting choice");
        game.addRobot(3, 1, Team::ENEMY);
        game.makeBarrier(2, 1);
        check(!game.usePlayerAbility(0, 2, 1), "Teleport accepted a wall");
        check(!game.usePlayerAbility(0, 3, 1), "Teleport accepted an enemy cell");
        check(!game.usePlayerAbility(0, 1, 1), "Teleport accepted caster's cell");
        check(!game.usePlayerAbility(0, -1, 1), "Teleport accepted coordinates outside field");
        check(!game.usePlayerAbility(0, 7, 1), "Teleport accepted distance 6");
        check(game.getPlayer().getEnergy() == GameConstants::PLAYER_ENERGY, "Invalid teleport consumed energy");

        check(game.usePlayerAbility(0, 6, 1), "Teleport rejected distance 5");
        check(game.getField().getRobotPosition(game.getPlayerId()) == std::pair<int, int>{6, 1},
              "Teleport did not change position");
        check(!game.getField().getRobotAt(1, 1), "Teleport left old cell occupied");
        check(game.isVisible(8, 1) && !game.isVisible(0, 1), "Teleport did not refresh visibility");
        check(game.usePlayerAbility(0, 5, 1) && game.usePlayerAbility(0, 6, 1), "Repeat teleport in same turn");
        check(!game.usePlayerAbility(0, 5, 1), "Teleport ignored energy");
        check(game.getField().getRobotPosition(game.getPlayerId()) == std::pair<int, int>{6, 1},
              "Teleport moved despite insufficient energy");
        check(game.getTurn() == 1 && game.getMovementPointsLeft() == GameConstants::PLAYER_SPEED,
              "Teleport consumed movement or advanced the turn");
    }

    void rankRewards() {
        Game game(10, 10, std::make_unique<Heal>());
        Robot& player = static_cast<AbilityWorld&>(game).getAbilityCaster(game.getPlayerId());
        check(game.getPendingRankRewards() == 0, "Rank 1 must not grant a reward");
        check(!game.learnPlayerAbility(std::make_unique<Teleport>()), "Learned without a rank reward");
        check(!game.upgradePlayerAbility(0), "Upgraded without a rank reward");

        player.gainExperience(75);
        check(game.getPendingRankRewards() == 0, "Partial XP granted a reward");
        player.gainExperience(25);
        check(game.getPendingRankRewards() == 1, "Rank 2 must grant one reward");
        check(!game.learnPlayerAbility(nullptr), "Accepted a missing ability");
        check(!game.learnPlayerAbility(std::make_unique<Heal>()), "Learned a duplicate ability");
        check(!game.upgradePlayerAbility(99), "Upgraded a missing slot");
        check(game.getPendingRankRewards() == 1, "Invalid choice consumed a rank reward");
        check(game.learnPlayerAbility(std::make_unique<RangedAttack>()), "Could not learn a new ability");
        check(game.getPendingRankRewards() == 0 && player.hasAbility(AbilityType::RANGED_ATTACK),
              "Learning did not consume exactly one rank reward");

        player.gainExperience(300);
        check(game.getPendingRankRewards() == 3, "Multiple ranks lost rewards");
        check(game.learnPlayerAbility(std::make_unique<AreaAttack>()), "Could not learn AreaAttack");
        check(game.learnPlayerAbility(std::make_unique<Teleport>()), "Could not learn Teleport");
        check(player.getAbilityCount() == 4, "All four abilities were not collected");
        check(!game.learnPlayerAbility(std::make_unique<Teleport>()), "Duplicate after collecting all abilities");
        check(game.upgradePlayerAbility(0), "Could not upgrade after collecting all abilities");
        check(game.getPendingRankRewards() == 0, "Multiple choices consumed the wrong number of rewards");
        check(!game.upgradePlayerAbility(0), "Reused a spent rank reward");
        player.takeDamage(50);
        int energyBefore = player.getEnergy();
        check(game.usePlayerAbility(0, 0, 0), "Learned and improved Heal did not work");
        check(player.getHealth() == player.getMaxHealth() - 20 &&
              player.getEnergy() == energyBefore - GameConstants::HEAL_ENERGY_COST, "Improved Heal effect");
        check(game.getTurn() == 1 && game.getMovementPointsLeft() == GameConstants::PLAYER_SPEED,
              "Rank choices consumed a turn or movement");
    }

    void upgradedAbilityEffects() {
        Game area(10, 10, std::make_unique<AreaAttack>());
        AbilityWorld& areaWorld = area;
        area.addRobot(3, 1, Team::ENEMY);
        check(!area.usePlayerAbility(0, 0, 0), "Base area radius changed");
        areaWorld.getAbilityCaster(0).gainExperience(100);
        check(area.upgradePlayerAbility(0), "Could not upgrade area radius");
        check(area.usePlayerAbility(0, 0, 0), "Upgraded area did not reach distance 2");
        check(area.getRobotById(1).getHealth() == GameConstants::ENEMY_HEALTH - GameConstants::AREA_ATTACK_DAMAGE,
              "Area upgrade changed damage");

        Game ranged(10, 10, std::make_unique<RangedAttack>());
        AbilityWorld& rangedWorld = ranged;
        ranged.addRobot(2, 1, Team::ENEMY);
        rangedWorld.getAbilityCaster(0).gainExperience(100);
        check(ranged.upgradePlayerAbility(0), "Could not upgrade ranged damage");
        check(ranged.usePlayerAbility(0, 2, 1), "Improved ranged attack failed");
        check(ranged.getRobotById(1).getHealth() == GameConstants::ENEMY_HEALTH -
              GameConstants::RANGED_ATTACK_DAMAGE - GameConstants::RANGED_ATTACK_UPGRADE_DAMAGE,
              "Ranged upgrade amount");

        Game teleport(10, 10, std::make_unique<Teleport>());
        Robot& player = static_cast<AbilityWorld&>(teleport).getAbilityCaster(0);
        player.gainExperience(400);
        for (int i = 0; i < 3; ++i) check(teleport.upgradePlayerAbility(0), "Teleport upgrade failed");
        check(player.getAbility(0).getEnergyCost() == GameConstants::TELEPORT_MIN_ENERGY_COST,
              "Teleport cost did not stop at the positive minimum");
        check(!player.getAbility(0).canUpgrade() && !teleport.upgradePlayerAbility(0),
              "Teleport accepted a useless upgrade at minimum cost");
        check(teleport.getPendingRankRewards() == 1, "Rejected teleport upgrade consumed a reward");
        player.spendEnergy(player.getEnergy() - 1);
        check(teleport.usePlayerAbility(0, 6, 1) && player.getEnergy() == 0,
              "Game did not use the reduced teleport cost");
        check(!teleport.usePlayerAbility(0, 5, 1), "Teleport became free");
        check(teleport.learnPlayerAbility(std::make_unique<Heal>()), "Could not spend remaining reward on learning");
    }

    void rewardsFromCombat() {
        Game game(10, 10, std::make_unique<RangedAttack>());
        AbilityWorld& world = game;
        Robot& player = world.getAbilityCaster(0);
        game.addRobot(9, 9, Team::ENEMY);
        for (int i = 0; i < 4; ++i) {
            game.addRobot(2, 1, Team::ENEMY);
            player.restoreEnergy(player.getMaxEnergy());
            check(game.usePlayerAbility(0, 2, 1) && game.usePlayerAbility(0, 2, 1), "Ranged XP kill");
        }
        check(player.getRank() == 2 && game.getPendingRankRewards() == 1, "Combat rank reward missing");
        check(game.upgradePlayerAbility(0) && game.getPendingRankRewards() == 0, "Combat upgrade failed");
        check(!world.dealDamage(0, 2, 1, 100) && game.getPendingRankRewards() == 0,
              "Repeated death granted another reward");

        Game area(10, 10, std::make_unique<AreaAttack>());
        AbilityWorld& areaWorld = area;
        areaWorld.getAbilityCaster(0).gainExperience(50);
        area.addRobot(0, 1, Team::ENEMY);
        area.addRobot(2, 1, Team::ENEMY);
        areaWorld.getAbilityCaster(1).takeDamage(30);
        areaWorld.getAbilityCaster(2).takeDamage(30);
        check(area.usePlayerAbility(0, 0, 0) && area.getStatus() == GameStatus::WON,
              "Area victory while gaining a rank");
        check(area.getPendingRankRewards() == 1 && area.learnPlayerAbility(std::make_unique<Heal>()),
              "Victory lost its rank reward");

        Game lost(10, 10, std::make_unique<Heal>());
        AbilityWorld& lostWorld = lost;
        lostWorld.getAbilityCaster(0).gainExperience(100);
        lost.addRobot(2, 1, Team::ENEMY);
        check(lostWorld.dealDamage(1, 1, 1, 1000), "Defeat setup");
        check(!lost.learnPlayerAbility(std::make_unique<Teleport>()) && !lost.upgradePlayerAbility(0),
              "Defeated player spent rank rewards");
    }

    void statusStackingAndLifetime() {
        Robot robot(100, 20, 50, 100, Team::PLAYER);
        robot.addStatus(std::make_unique<Slow>());
        robot.addStatus(std::make_unique<Slow>());
        check(robot.getStatusCount() == 1 && findStatus(robot, StatusType::SLOW)->getValue() == 2,
              "Slow durations were not merged");
        check(!robot.canMove(), "Slow did not block movement");
        robot.processStatusesAtTurnEnd();
        check(!robot.canMove() && findStatus(robot, StatusType::SLOW)->getValue() == 1, "Slow expired too early");
        robot.processStatusesAtTurnEnd();
        check(robot.canMove() && robot.getStatusCount() == 0, "Slow did not expire");

        robot.addStatus(std::make_unique<Overload>());
        robot.addStatus(std::make_unique<Overload>());
        robot.processStatusesAtTurnEnd();
        check(robot.getStatusCount() == 1, "Overload stacked or expired at turn end");
        check(!robot.tryUseAbility() && robot.getStatusCount() == 0, "Overload was not consumed by an attempt");
        check(robot.tryUseAbility(), "Overload blocked more than one attempt");

        robot.addStatus(std::make_unique<Burning>(2));
        robot.addStatus(std::make_unique<Burning>(3));
        check(robot.getStatusCount() == 1 && findStatus(robot, StatusType::BURNING)->getValue() == 5,
              "Burning duration did not stack");
        for (int i = 0; i < 5; ++i) robot.processStatusesAtTurnEnd();
        check(robot.getHealth() == 100 - 5 * GameConstants::BURNING_DAMAGE && robot.getStatusCount() == 0,
              "Burning damage or lifetime");
        robot.processStatusesAtTurnEnd();
        check(robot.getHealth() == 100 - 5 * GameConstants::BURNING_DAMAGE, "Expired burning dealt damage");
        expectThrow<std::invalid_argument>([&] { robot.addStatus(nullptr); });
        expectThrow<std::invalid_argument>([] { Burning invalid(0); });
    }

    void shieldsAndBurning() {
        Robot robot(100, 20, 50, 100, Team::PLAYER);
        robot.addStatus(std::make_unique<Shield>(10));
        robot.addStatus(std::make_unique<Shield>(20));
        check(robot.getStatusCount() == 1 && findStatus(robot, StatusType::SHIELD)->getValue() == 30,
              "Shield strengths did not stack");
        robot.takeDamage(10);
        check(robot.getHealth() == 100 && findStatus(robot, StatusType::SHIELD)->getValue() == 20,
              "Shield did not absorb a small hit");
        robot.takeDamage(25);
        check(robot.getHealth() == 95 && robot.getStatusCount() == 0, "Shield remainder damage");
        robot.addStatus(std::make_unique<Shield>(10));
        robot.takeDamage(10);
        check(robot.getHealth() == 95 && robot.getStatusCount() == 0, "Exact shield exhaustion");

        for (bool shieldFirst : {false, true}) {
            Robot burning(100, 20, 50, 100, Team::PLAYER);
            if (shieldFirst) burning.addStatus(std::make_unique<Shield>(2 * GameConstants::BURNING_DAMAGE));
            burning.addStatus(std::make_unique<Burning>(3));
            if (!shieldFirst) burning.addStatus(std::make_unique<Shield>(2 * GameConstants::BURNING_DAMAGE));
            burning.processStatusesAtTurnEnd();
            burning.processStatusesAtTurnEnd();
            check(burning.getHealth() == 100 && findStatus(burning, StatusType::SHIELD) == nullptr,
                  "Shield did not absorb periodic damage");
            burning.processStatusesAtTurnEnd();
            check(burning.getHealth() == 100 - GameConstants::BURNING_DAMAGE && burning.getStatusCount() == 0,
                  "Burning and shield expiry depended on insertion order");
        }
    }

    void statusMovementAndAbilities() {
        Game slowed(10, 10, std::make_unique<Teleport>());
        slowed.addRobot(9, 9, Team::ENEMY);
        slowed.addCellStatus(1, 2, std::make_unique<Slow>(2));
        check(slowed.usePlayerAbility(0, 1, 2), "Teleport did not enter a status cell");
        check(!slowed.getPlayer().canMove() && slowed.getField().getCellStatusCount(1, 2) == 0,
              "Landing did not apply and consume the cell status");
        int energy = slowed.getPlayer().getEnergy();
        slowed.processPlayerMove(0, 2);
        check(slowed.getField().getRobotPosition(0) == std::pair<int, int>{1, 2} &&
              slowed.getMovementPointsLeft() == GameConstants::PLAYER_SPEED, "Slow allowed movement or charged it");
        check(!slowed.usePlayerAbility(0, 0, 2) && slowed.getPlayer().getEnergy() == energy,
              "Slow allowed teleport or charged a failed teleport");
        slowed.finishTurn();
        check(!slowed.getPlayer().canMove(), "Stacked slow expired after one turn");
        slowed.finishTurn();
        check(slowed.getPlayer().canMove() && slowed.usePlayerAbility(0, 1, 1), "Slow did not expire after two turns");

        Game overload(10, 10, std::make_unique<RangedAttack>());
        Robot& player = static_cast<AbilityWorld&>(overload).getAbilityCaster(0);
        overload.addRobot(2, 1, Team::ENEMY);
        player.addStatus(std::make_unique<Overload>());
        player.addStatus(std::make_unique<Overload>());
        check(!overload.usePlayerAbility(99, 2, 1) && player.getStatusCount() == 1, "Invalid slot consumed overload");
        check(!overload.usePlayerAbility(0, 9, 9) && player.getStatusCount() == 0 && player.getEnergy() == 50,
              "Overload must consume an attempt before checking target or energy");
        check(overload.getLastEvent().find("Overload") != std::string::npos, "Overload feedback lost");
        check(overload.usePlayerAbility(0, 2, 1) && overload.getRobotById(1).getHealth() == 20,
              "Ability remained blocked after overload");
        player.addStatus(std::make_unique<Overload>());
        player.spendEnergy(player.getEnergy());
        check(!overload.usePlayerAbility(0, 2, 1) && player.getStatusCount() == 0 && player.getEnergy() == 0,
              "Overload survived a real attempt with insufficient energy");

        Game shield(10, 10, std::make_unique<RangedAttack>());
        shield.addRobot(2, 1, Team::ENEMY);
        static_cast<AbilityWorld&>(shield).getAbilityCaster(1).addStatus(std::make_unique<Shield>(40));
        check(shield.usePlayerAbility(0, 2, 1) && shield.getRobotById(1).getHealth() == 50 &&
              shield.getPlayer().getEnergy() == 35, "Shielded attack did not count as successful");
        check(shield.usePlayerAbility(0, 2, 1) && shield.getRobotById(1).getHealth() == 30,
              "Shield overflow did not reach health through Game");
    }

    void cellStatusConsumption() {
        Cell cell(true);
        cell.addStatus(std::make_unique<Burning>(2));
        cell.addStatus(std::make_unique<Burning>(3));
        expectThrow<std::invalid_argument>([&] { cell.addStatus(std::make_unique<Slow>()); });
        Robot first(100, 20, 50, 100, Team::PLAYER);
        cell.applyStatuses(first);
        check(first.getStatusCount() == 1 && findStatus(first, StatusType::BURNING)->getValue() == 5 &&
              cell.getStatusCount() == 1, "Cell did not apply all effects and remove exactly one");
        first.processStatusesAtTurnEnd();
        Robot second(100, 20, 50, 100, Team::ENEMY);
        cell.applyStatuses(second);
        int duration = findStatus(second, StatusType::BURNING)->getValue();
        check((duration == 2 || duration == 3) && cell.getStatusCount() == 0, "Cell effects were shared with a robot");
        cell.applyStatuses(second);
        check(findStatus(second, StatusType::BURNING)->getValue() == duration, "Empty cell applied an effect");
        cell.addStatus(std::make_unique<Shield>(20));
        cell.setWalkable(false);
        check(cell.getStatusCount() == 0, "Blocked cell kept effects");

        Game game(10, 10);
        game.addRobot(9, 9, Team::ENEMY);
        game.addCellStatus(1, 2, std::make_unique<Slow>());
        game.addCellStatus(1, 2, std::make_unique<Overload>());
        game.processPlayerMove(1, 2);
        check(game.getPlayer().getStatusCount() == 2 && game.getField().getCellStatusCount(1, 2) == 1,
              "Normal movement did not apply both cell effects");
        game.finishTurn();
        game.processPlayerMove(0, 2);
        game.processPlayerMove(1, 2);
        check(game.getField().getCellStatusCount(1, 2) == 0, "Re-entry did not consume the remaining cell effect");
    }

    void statusDeathsAndEnemyMovement() {
        Game enemy(10, 10);
        enemy.addRobot(3, 1, Team::ENEMY);
        enemy.addCellStatus(2, 1, std::make_unique<Slow>());
        enemy.finishTurn();
        check(enemy.getField().getRobotPosition(1) == std::pair<int, int>{2, 1} &&
              enemy.getPlayer().getHealth() == 100, "Enemy ignored slow received during movement");
        enemy.finishTurn();
        check(enemy.getPlayer().getHealth() == 90, "Enemy did not resume movement after slow expired");

        Game victory(10, 10);
        victory.addRobot(3, 1, Team::ENEMY);
        victory.addFactory(8, 8, 1);
        static_cast<AbilityWorld&>(victory).getAbilityCaster(1).takeDamage(45);
        victory.addCellStatus(2, 1, std::make_unique<Burning>(1));
        check(victory.finishTurn() == GameStatus::WON, "Burning did not resolve enemy death and victory");
        check(!victory.getField().getRobotAt(2, 1) && victory.getPlayer().getExperience() == 0,
              "Environment death left a placement or granted player XP");
        expectThrow<std::out_of_range>([&] { victory.getRobotById(1); });
        check(victory.getEnemiesRemaining() == 0, "Factory spawned after the level ended");

        Game defeat(10, 10);
        defeat.addRobot(9, 9, Team::ENEMY);
        Robot& player = static_cast<AbilityWorld&>(defeat).getAbilityCaster(0);
        player.takeDamage(95);
        player.addStatus(std::make_unique<Burning>(1));
        check(defeat.finishTurn() == GameStatus::LOST && !defeat.getPlayer().isAlive(),
              "Burning did not resolve player defeat");
        check(!defeat.getField().getRobotAt(1, 1) && Renderer().render(defeat).find("0/100") != std::string::npos,
              "Burning defeat broke placement or final screen");
        check(defeat.getTurn() == 1, "Turn advanced after burning defeat");
    }

    void generatedCellsAndVisibility() {
        int counts[3] = {};
        for (int map = 0; map < 40; ++map) {
            GameField field(30, 30);
            field.placeRobot(0, 1, 1);
            field.setWalkable(2, 1, false);
            field.placeFactory(25, 25);
            field.generateStatuses();
            for (int y = 0; y < 30; ++y) {
                for (int x = 0; x < 30; ++x) {
                    std::size_t count = field.getCellStatusCount(x, y);
                    check(count <= 2, "Generated more than two cell effects");
                    if (!field.isWalkable(x, y) || field.getRobotAt(x, y).has_value()) {
                        check(count == 0, "Generated effects under a robot or a wall/factory");
                    } else {
                        ++counts[count];
                    }
                }
            }
        }
        check(counts[0] > counts[1] && counts[1] > counts[2] && counts[2] > 0,
              "Generated cell frequencies do not decrease with effect count");

        Game visible(10, 10);
        visible.addCellStatus(1, 2, std::make_unique<Shield>(20));
        visible.addCellStatus(9, 9, std::make_unique<Burning>(3));
        std::string screen = Renderer().render(visible);
        check(std::count(screen.begin(), screen.end(), '*') == 2, "Status cells leaked through fog of war");
        check(screen.find("STATUSES: None") != std::string::npos, "Empty status list rendering");
        static_cast<AbilityWorld&>(visible).getAbilityCaster(0).addStatus(std::make_unique<Shield>(20));
        check(Renderer().render(visible).find("Shield (20)") != std::string::npos, "Active status rendering");
    }

    void attackStatusEffects() {
        Game area(10, 10, std::make_unique<AreaAttack>());
        AbilityWorld& areaWorld = area;
        area.addRobot(1, 0, Team::ENEMY);
        area.addRobot(0, 1, Team::PLAYER);
        area.addRobot(9, 9, Team::ENEMY);
        areaWorld.getAbilityCaster(1).addStatus(std::make_unique<Overload>());
        areaWorld.getAbilityCaster(2).addStatus(std::make_unique<Shield>(100));
        for (int i = 0; i < 3; ++i) {
            check(area.usePlayerAbility(0, 0, 0), "Area attack with overload failed");
            check(findStatus(area.getRobotById(2), StatusType::OVERLOAD)->getValue() == 1,
                  "Area attack missed a shielded ally or stacked overload attempts");
            if (i < 2) {
                check(findStatus(area.getRobotById(1), StatusType::OVERLOAD)->getValue() == 1,
                      "Area attack failed to merge enemy overload");
            }
        }
        check(area.getPlayer().getStatusCount() == 0 && area.getPlayer().getExperience() == 25,
              "Area attack affected the caster or lost lethal-hit XP");
        expectThrow<std::out_of_range>([&] { area.getRobotById(1); });
        check(area.getRobotById(2).getHealth() == 50 &&
              findStatus(area.getRobotById(2), StatusType::SHIELD)->getValue() == 40,
              "Area attack changed shield absorption");
        check(!areaWorld.getAbilityCaster(2).tryUseAbility(), "Area overload did not block one ability attempt");

        Game ranged(10, 10, std::make_unique<RangedAttack>());
        AbilityWorld& rangedWorld = ranged;
        ranged.addRobot(2, 1, Team::ENEMY);
        ranged.addRobot(9, 9, Team::ENEMY);
        rangedWorld.getAbilityCaster(1).addStatus(std::make_unique<Shield>(40));
        check(!ranged.usePlayerAbility(0, 3, 3) && ranged.getPlayer().getEnergy() == 50,
              "Empty ranged target consumed energy");
        check(ranged.usePlayerAbility(0, 2, 1), "Shielded ranged attack failed");
        const Status* burning = findStatus(ranged.getRobotById(1), StatusType::BURNING);
        check(burning && burning->getValue() == GameConstants::RANGED_ATTACK_BURNING_DURATION &&
              burning->getDamageSource() == ranged.getPlayerId(), "Ranged burning duration or source");
        check(ranged.getRobotById(1).getHealth() == 50, "Ranged attack bypassed shield");
        check(ranged.usePlayerAbility(0, 2, 1), "Repeated ranged attack failed");
        check(findStatus(ranged.getRobotById(1), StatusType::BURNING)->getValue() ==
              2 * GameConstants::RANGED_ATTACK_BURNING_DURATION, "Ranged burning did not extend duration");
        ranged.finishTurn();
        check(ranged.getRobotById(1).getHealth() == 25, "Ranged burning periodic damage");
        check(ranged.usePlayerAbility(0, 2, 1), "Lethal ranged attack with burning");
        expectThrow<std::out_of_range>([&] { ranged.getRobotById(1); });
        check(ranged.getPlayer().getExperience() == 25, "Lethal ranged status changed XP");
    }

    void overhealShields() {
        const int startingHealth[] = {50, 80, 95, 100};
        const int expectedHealth[] = {70, 100, 100, 100};
        const int expectedShield[] = {0, 0, 15, 20};
        for (int i = 0; i < 4; ++i) {
            Game game(10, 10, std::make_unique<Heal>());
            Robot& player = static_cast<AbilityWorld&>(game).getAbilityCaster(0);
            if (startingHealth[i] < 100) player.takeDamage(100 - startingHealth[i]);
            check(game.usePlayerAbility(0, 999, 999), "Heal with excess calculation failed");
            const Status* shield = findStatus(player, StatusType::SHIELD);
            check(player.getHealth() == expectedHealth[i] && player.getEnergy() == 35, "Heal health or energy");
            check((shield ? shield->getValue() : 0) == expectedShield[i], "Incorrect excess healing shield");
        }

        Game repeat(10, 10, std::make_unique<Heal>());
        check(repeat.usePlayerAbility(0, 0, 0) && repeat.usePlayerAbility(0, 0, 0),
              "Repeated full-health healing failed");
        check(findStatus(repeat.getPlayer(), StatusType::SHIELD)->getValue() == 40 &&
              repeat.getPlayer().getEnergy() == 20, "Repeated overheal shield did not stack");

        Game upgraded(10, 10, std::make_unique<Heal>());
        Robot& player = static_cast<AbilityWorld&>(upgraded).getAbilityCaster(0);
        player.takeDamage(5);
        player.getAbility(0).upgrade();
        check(upgraded.usePlayerAbility(0, 0, 0) &&
              findStatus(player, StatusType::SHIELD)->getValue() == 25, "Upgraded heal excess shield");

        Game blocked(10, 10, std::make_unique<Heal>());
        Robot& blockedPlayer = static_cast<AbilityWorld&>(blocked).getAbilityCaster(0);
        blockedPlayer.addStatus(std::make_unique<Overload>());
        check(!blocked.usePlayerAbility(0, 0, 0) && blockedPlayer.getStatusCount() == 0 &&
              blockedPlayer.getEnergy() == 50, "Overload allowed an overheal shield or spent energy");
        blockedPlayer.spendEnergy(50);
        check(!blocked.usePlayerAbility(0, 0, 0) && blockedPlayer.getStatusCount() == 0,
              "Insufficient energy still created a shield");

        Game ally(10, 10);
        ally.addRobot(1, 2, Team::PLAYER);
        static_cast<AbilityWorld&>(ally).getAbilityCaster(1).takeDamage(5);
        ally.processPlayerMove(1, 2);
        check(ally.getRobotById(1).getHealth() == 50 && ally.getRobotById(1).getStatusCount() == 0,
              "Ordinary ally healing unexpectedly created a shield");
    }

    void burningKillAttribution() {
        Game game(10, 10, std::make_unique<RangedAttack>());
        AbilityWorld& world = game;
        Robot& player = world.getAbilityCaster(0);
        player.gainExperience(75);
        game.addRobot(2, 1, Team::ENEMY);
        world.getAbilityCaster(1).takeDamage(15);
        check(game.usePlayerAbility(0, 2, 1) && game.getRobotById(1).getHealth() == 5, "Delayed kill setup");
        check(player.getRank() == 1 && player.getExperience() == 75, "Awarded XP before burning death");
        check(game.finishTurn() == GameStatus::WON, "Burning from ranged attack did not win the game");
        check(player.getRank() == 2 && player.getExperience() == 0 && game.getPendingRankRewards() == 1,
              "Delayed burning kill lost player XP or rank reward");
        check(!game.getField().getRobotAt(2, 1), "Delayed kill left a placement");
        check(game.learnPlayerAbility(std::make_unique<Heal>()), "Victory rank reward unavailable");
        check(!game.usePlayerAbility(0, 2, 1) && player.getExperience() == 0, "Delayed kill awarded repeated XP");

        Robot burning(100, 20, 50, 100, Team::ENEMY);
        burning.addStatus(std::make_unique<Burning>(1, 0));
        burning.addStatus(std::make_unique<Burning>(2, 7));
        check(findStatus(burning, StatusType::BURNING)->getValue() == 3 &&
              findStatus(burning, StatusType::BURNING)->getDamageSource() == 7, "Latest burning source did not win");
        check(burning.processStatusesAtTurnEnd() == 7, "Burning source was not returned to Game");
        burning.addStatus(std::make_unique<Burning>(1));
        check(!burning.processStatusesAtTurnEnd().has_value(), "Environmental reapplication kept an attacker");

        Game defeated(10, 10);
        defeated.addRobot(9, 9, Team::ENEMY);
        AbilityWorld& defeatedWorld = defeated;
        defeatedWorld.getAbilityCaster(0).takeDamage(94);
        check(defeatedWorld.dealDamage(1, 1, 1, 1, std::make_unique<Burning>(1, 1)), "Enemy burn setup");
        check(defeated.finishTurn() == GameStatus::LOST && !defeated.getPlayer().isAlive(),
              "Enemy burning did not resolve player defeat");
    }

    void inventoryItems() {
        Game game(10, 10);
        Robot& player = static_cast<AbilityWorld&>(game).getAbilityCaster(0);
        game.addRobot(9, 9, Team::ENEMY);
        game.addRobot(9, 8, Team::PLAYER);
        check(player.hasInventory() && player.getInventory().getItemCount() == 0, "Player inventory missing");
        check(!game.getRobotById(1).hasInventory() && !game.getRobotById(2).hasInventory(),
              "NPC received an inventory");
        expectThrow<std::logic_error>([&] { game.getRobotById(2).getInventory(); });
        expectThrow<std::invalid_argument>([] { Robot enemy(50, 10, 50, 100, Team::ENEMY, true); });

        Inventory& inventory = player.getInventory();
        inventory.addItem(Item::create(ItemType::HEALTH));
        inventory.addItem(Item::create(ItemType::ENERGY));
        inventory.addItem(Item::create(ItemType::ATTACK));
        expectThrow<std::invalid_argument>([&] { inventory.addItem(nullptr); });
        check(!game.usePlayerItem(99) && inventory.getItemCount() == 3, "Invalid slot consumed an item");
        check(!game.usePlayerItem(0) && inventory.getItemCount() == 3, "Full HP consumed a health item");
        player.takeDamage(45);
        check(game.usePlayerItem(0) && player.getHealth() == 85 && inventory.getItemCount() == 2,
              "Health item effect or consumption");
        check(inventory.getItem(0).getType() == ItemType::ENERGY, "Inventory slots did not shift after use");
        check(!game.usePlayerItem(0) && inventory.getItemCount() == 2, "Full energy consumed an energy item");
        player.spendEnergy(35);
        check(game.usePlayerItem(0) && player.getEnergy() == 35 && inventory.getItemCount() == 1,
              "Energy item effect or consumption");
        check(game.usePlayerItem(0) && player.getAttack() == 30 &&
              player.getAttackBoostTurnsLeft() == 3 && inventory.getItemCount() == 0, "Attack item effect");
        check(!game.usePlayerItem(0), "Used an item from an empty inventory");
        check(game.getTurn() == 1 && game.getMovementPointsLeft() == GameConstants::PLAYER_SPEED &&
              player.getEnergy() == 35, "Items consumed energy, movement, or a turn");
    }

    void itemLimitsAndAttackDuration() {
        Game game(10, 10);
        Robot& player = static_cast<AbilityWorld&>(game).getAbilityCaster(0);
        player.takeDamage(5);
        player.addStatus(std::make_unique<Overload>());
        player.addStatus(std::make_unique<Slow>());
        player.getInventory().addItem(std::make_unique<HealthItem>());
        check(game.usePlayerItem(0) && player.getHealth() == 100 &&
              findStatus(player, StatusType::SHIELD) == nullptr, "Health item limit or unexpected overheal shield");
        check(findStatus(player, StatusType::OVERLOAD) && !player.canMove(),
              "Item use consumed overload or slow");
        player.spendEnergy(5);
        player.getInventory().addItem(std::make_unique<EnergyItem>());
        check(game.usePlayerItem(0) && player.getEnergy() == 50, "Energy item exceeded the maximum");

        player.getInventory().addItem(std::make_unique<AttackItem>());
        player.getInventory().addItem(std::make_unique<AttackItem>());
        check(game.usePlayerItem(0), "First attack booster");
        player.processStatusesAtTurnEnd();
        check(player.getAttackBoostTurnsLeft() == 2, "Attack duration did not decrease at turn end");
        check(game.usePlayerItem(0) && player.getAttackBoostTurnsLeft() == 5 && player.getAttack() == 30,
              "Repeated booster must extend duration");
        player.gainExperience(100);
        check(player.getAttack() == 32, "Rank bonus was lost during a temporary attack boost");
        Robot target(50, 10, 50, 100, Team::ENEMY);
        player.interactWith(target);
        check(target.getHealth() == 18, "Direct interaction ignored temporary attack");
        for (int i = 0; i < 5; ++i) player.processStatusesAtTurnEnd();
        check(player.getAttack() == 22 && player.getAttackBonus() == 0 &&
              player.getAttackBoostTurnsLeft() == 0, "Boost expiry removed base attack or rank bonus");
        player.getInventory().addItem(std::make_unique<HealthItem>());
        player.takeDamage(1000);
        check(!game.usePlayerItem(0) && player.getInventory().getItemCount() == 1,
              "Dead player used or lost an item");
    }

    void itemPickupOnlyForPlayer() {
        Cell cell(true);
        cell.addStatus(std::make_unique<ItemPickup>(ItemType::HEALTH));
        Robot enemy(50, 10, 50, 100, Team::ENEMY);
        Robot ally(50, 10, 50, 100, Team::PLAYER);
        cell.applyStatuses(enemy);
        cell.applyStatuses(ally);
        check(cell.getStatusCount() == 1 && enemy.getStatusCount() == 0 && ally.getStatusCount() == 0,
              "NPC activated or consumed an item pickup");
        check(!enemy.addStatus(std::make_unique<ItemPickup>(ItemType::ATTACK)), "Enemy accepted pickup status");

        Game game(10, 10);
        Robot& player = static_cast<AbilityWorld&>(game).getAbilityCaster(0);
        cell.applyStatuses(player);
        check(cell.getStatusCount() == 0 && player.getInventory().getItemCount() == 1 &&
              player.getInventory().getItem(0).getType() == ItemType::HEALTH &&
              player.getStatusCount() == 0, "Player pickup was not immediate or stayed as an active status");

        Cell mixed(true);
        mixed.addStatus(std::make_unique<ItemPickup>(ItemType::ENERGY));
        mixed.addStatus(std::make_unique<Slow>());
        mixed.applyStatuses(enemy);
        check(!enemy.canMove() && mixed.getStatusCount() == 1, "NPC did not apply the regular effect");
        mixed.applyStatuses(player);
        check(mixed.getStatusCount() == 0 && player.getInventory().getItemCount() == 2 &&
              player.getInventory().getItem(1).getType() == ItemType::ENERGY,
              "NPC removed the player's pickup from a mixed cell");

        Cell multiple(true);
        multiple.addStatus(std::make_unique<ItemPickup>(ItemType::ATTACK));
        multiple.addStatus(std::make_unique<ItemPickup>(ItemType::ATTACK));
        multiple.applyStatuses(player);
        check(multiple.getStatusCount() == 1 && player.getInventory().getItemCount() == 4,
              "Two pickup effects did not each grant an item");
        multiple.applyStatuses(player);
        check(multiple.getStatusCount() == 0 && player.getInventory().getItemCount() == 5,
              "Second visit did not consume the remaining pickup");
    }

    void inventoryGameEntryPoints() {
        Game game(10, 10, std::make_unique<Teleport>());
        AbilityWorld& world = game;
        Robot& player = world.getAbilityCaster(0);
        game.addRobot(9, 9, Team::ENEMY);
        game.addCellStatus(1, 2, std::make_unique<ItemPickup>(ItemType::HEALTH));
        game.processPlayerMove(1, 2);
        check(player.getInventory().getItemCount() == 1 && game.getField().getCellStatusCount(1, 2) == 0,
              "Normal movement did not collect an item");
        player.takeDamage(20);
        check(game.usePlayerItem(0) && player.getHealth() == 100, "Collected health item could not be used");
        game.addCellStatus(0, 2, std::make_unique<ItemPickup>(ItemType::ENERGY));
        check(game.usePlayerAbility(0, 0, 2) && player.getEnergy() == 35 &&
              player.getInventory().getItemCount() == 1, "Teleport did not collect an item");
        check(game.usePlayerItem(0) && player.getEnergy() == 50, "Collected energy item could not be used");
        game.addCellStatus(1, 2, std::make_unique<ItemPickup>(ItemType::ATTACK));
        game.processPlayerMove(1, 2);
        check(game.usePlayerItem(0) && player.getAttack() == 30, "Collected attack item could not be used");
        check(game.getMovementPointsLeft() == 1 && game.getTurn() == 1, "Inventory advanced the game");
        game.finishTurn();
        check(player.getAttackBoostTurnsLeft() == 2 && game.getTurn() == 2, "Game did not tick attack duration");
        check(Renderer().render(game).find("ATTACK BONUS: +10 (2 turns)") != std::string::npos &&
              Renderer().render(game).find("INVENTORY: 0 items") != std::string::npos, "Inventory/boost display");

        Game npc(10, 10, std::make_unique<Teleport>());
        AbilityWorld& npcWorld = npc;
        npc.addRobot(3, 1, Team::ENEMY);
        npc.addRobot(9, 9, Team::ENEMY);
        npc.addCellStatus(2, 1, std::make_unique<ItemPickup>(ItemType::ENERGY));
        npc.finishTurn();
        check(npc.getField().getCellStatusCount(2, 1) == 1 && !npc.getRobotById(1).hasInventory(),
              "Enemy movement consumed an item cell");
        check(npcWorld.dealDamage(0, 2, 1, 100), "NPC removal setup");
        check(npc.usePlayerAbility(0, 2, 1) && npc.getPlayer().getInventory().getItemCount() == 1,
              "Player could not collect the item left by an enemy");
    }

    void displayModes() {
        Game game(10, 10);
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(1, 2, Team::PLAYER);
        game.addRobot(9, 9, Team::ENEMY);
        game.makeBarrier(0, 1);
        game.addFactory(3, 0, 3);
        game.addCellStatus(0, 2, std::make_unique<Shield>(20));
        game.addCellStatus(1, 1, std::make_unique<Shield>(20));
        game.addCellStatus(1, 2, std::make_unique<Overload>());
        game.addCellStatus(2, 1, std::make_unique<Burning>(3));
        game.addCellStatus(9, 8, std::make_unique<Burning>(3));

        Renderer renderer;
        std::string standard = renderer.render(game);
        std::string board = renderedBoard(standard, 10);
        check(renderer.getMode() == DisplayMode::STANDARD && standard.find('\x1b') == std::string::npos,
              "Standard mode must start without color sequences");

        renderer.nextMode();
        std::string enemies = renderer.render(game);
        check(renderer.getMode() == DisplayMode::ENEMIES &&
              enemies.find("\x1b[91mE\x1b[0m") != std::string::npos &&
              enemies.find("\x1b[91mP") == std::string::npos, "Enemy highlighting or ally classification");
        check(enemies.find("\x1b[93m") == std::string::npos &&
              enemies.find("\x1b[96m") == std::string::npos, "Enemy mode highlighted other cell types");
        check(renderedBoard(enemies, 10) == board, "Enemy mode changed the board symbols");

        renderer.nextMode();
        std::string walls = renderer.render(game);
        check(renderer.getMode() == DisplayMode::WALLS &&
              walls.find("\x1b[93m#\x1b[0m") != std::string::npos &&
              walls.find("\x1b[93mF\x1b[0m") != std::string::npos, "Walls or factory highlighting");
        check(walls.find("\x1b[91m") == std::string::npos &&
              walls.find("\x1b[96m") == std::string::npos, "Wall mode highlighted other cell types");
        check(renderedBoard(walls, 10) == board, "Wall mode changed the board symbols");

        renderer.nextMode();
        std::string statuses = renderer.render(game);
        check(renderer.getMode() == DisplayMode::STATUSES &&
              statuses.find("\x1b[96m*\x1b[0m") != std::string::npos &&
              statuses.find("\x1b[96mP\x1b[0m") != std::string::npos &&
              statuses.find("\x1b[96mE\x1b[0m") != std::string::npos, "Status highlighting on empty and occupied cells");
        check(statuses.find("\x1b[91m") == std::string::npos &&
              statuses.find("\x1b[93m") == std::string::npos, "Status mode highlighted other cell types");
        check(renderedBoard(statuses, 10) == board, "Status mode changed the board symbols");

        renderer.nextMode();
        check(renderer.getMode() == DisplayMode::STANDARD && renderer.render(game) == standard,
              "Display cycle did not return to the original view");
        check(game.getTurn() == 1 && game.getMovementPointsLeft() == GameConstants::PLAYER_SPEED &&
              game.getPlayer().getEnergy() == GameConstants::PLAYER_ENERGY &&
              game.getPlayer().getHealth() == GameConstants::PLAYER_HEALTH &&
              game.getPlayer().getStatusCount() == 0 &&
              game.getField().getRobotPosition(0) == std::pair<int, int>{1, 1} &&
              game.getField().getCellStatusCount(1, 1) == 1, "Rendering mutated game state or applied cell effects");
    }

    void customDisplay() {
        const char* modes[] = {"standard", "enemies", "walls", "statuses"};
        const char* cells[] = {"unknown", "empty", "player", "ally", "enemy", "wall", "factory", "slow", "status"};
        const char* symbols[] = {"?.@+x#F:!", "?.@+X#F:!", "?.@+x%H:!", "?.@+x#F:$"};
        const int colors[4][9] = {
            {0, 0, 92, 92, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 91, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 93, 93, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 95}
        };
        std::ostringstream file;
        for (int mode = 0; mode < 4; ++mode) {
            for (int cell = 0; cell < 9; ++cell) {
                file << modes[mode] << ' ' << cells[cell] << ' ' << symbols[mode][cell] << ' '
                     << colors[mode][cell] << '\n';
            }
        }

        std::istringstream config(file.str());
        Renderer<FilePalette> renderer{FilePalette(config)};
        Game game(10, 10);
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(1, 2, Team::PLAYER);
        game.addRobot(9, 9, Team::ENEMY);
        game.makeBarrier(0, 1);
        game.makeBarrier(9, 8);
        game.addFactory(3, 0, 3);
        game.makeCellSlow(0, 0);
        game.addCellStatus(0, 2, std::make_unique<Shield>(20));
        game.addCellStatus(1, 1, std::make_unique<Burning>(3));
        game.addCellStatus(9, 7, std::make_unique<Burning>(3));

        std::string standard = renderer.render(game);
        check(standard.find("\x1b[92m@\x1b[0m") != std::string::npos &&
              standard.find("\x1b[92m+\x1b[0m") != std::string::npos &&
              renderedBoard(standard, 10).find("|:.") != std::string::npos,
              "Custom player, ally or slow terrain appearance");

        renderer.nextMode();
        std::string enemies = renderer.render(game);
        std::string board = renderedBoard(enemies, 10);
        check(enemies.find("\x1b[91mX\x1b[0m") != std::string::npos &&
              std::count(board.begin(), board.end(), 'X') == 1, "Custom enemies revealed a hidden robot");

        renderer.nextMode();
        std::string walls = renderer.render(game);
        board = renderedBoard(walls, 10);
        check(walls.find("\x1b[93m%\x1b[0m") != std::string::npos &&
              walls.find("\x1b[93mH\x1b[0m") != std::string::npos &&
              std::count(board.begin(), board.end(), '%') == 1, "Custom wall or factory appearance");

        renderer.nextMode();
        std::string statuses = renderer.render(game);
        board = renderedBoard(statuses, 10);
        check(statuses.find("\x1b[95m$\x1b[0m") != std::string::npos &&
              statuses.find("\x1b[95m@\x1b[0m") != std::string::npos &&
              statuses.find("$ - Cell with statuses") != std::string::npos &&
              std::count(board.begin(), board.end(), '$') == 1, "Custom status color, glyph or legend");

        renderer.nextMode();
        check(renderer.render(game) == standard && game.getPlayer().getStatusCount() == 0 &&
              game.getField().getCellStatusCount(1, 1) == 1, "Custom renderer changed the game or mode cycle");

        const std::string valid = file.str();
        const std::string invalid[] = {
            valid.substr(0, valid.find("statuses status")),
            valid + "standard player @ 92\n",
            "standard empty . 200\n" + valid,
            "standard empty .. 0\n" + valid,
            "night player @ 92\n" + valid
        };
        for (const auto& entry : invalid) {
            std::istringstream badConfig(entry);
            expectThrow<std::runtime_error>([&] { FilePalette palette(badConfig); });
        }
    }

    void displayVisibilityAndCellChanges() {
        Game game(10, 10);
        game.makeBarrier(0, 1);
        game.makeBarrier(9, 8);
        game.addFactory(0, 3, 3);
        game.addRobot(9, 9, Team::ENEMY);
        game.addCellStatus(0, 2, std::make_unique<Shield>(20));
        game.addCellStatus(9, 7, std::make_unique<Burning>(3));
        check(game.isDiscovered(0, 1) && game.isDiscovered(1, 3), "Remembered terrain setup");
        check(static_cast<AbilityWorld&>(game).teleportRobot(0, 6, 6), "Viewpoint change setup");

        Renderer renderer;
        renderer.nextMode();
        std::string enemies = renderer.render(game);
        check(enemies.find("\x1b[91m") == std::string::npos, "Enemy mode revealed an enemy outside visibility");
        renderer.nextMode();
        std::string walls = renderer.render(game);
        check(walls.find("\x1b[93m#\x1b[0m") != std::string::npos &&
              walls.find("\x1b[93mF\x1b[0m") != std::string::npos, "Forgot discovered wall/factory");
        std::string board = renderedBoard(walls, 10);
        check(std::count(board.begin(), board.end(), '#') == 1 && !game.isDiscovered(9, 8),
              "Wall mode revealed undiscovered terrain");
        renderer.nextMode();
        check(renderer.render(game).find("\x1b[96m") == std::string::npos &&
              game.getField().getCellStatusCount(0, 2) == 1, "Status mode revealed hidden cell effects");

        Game consumed(10, 10);
        consumed.addCellStatus(1, 2, std::make_unique<Shield>(20));
        check(renderer.render(consumed).find("\x1b[96m*\x1b[0m") != std::string::npos,
              "Initial status cell was not highlighted");
        check(static_cast<AbilityWorld&>(consumed).teleportRobot(0, 1, 2), "Cell consumption setup");
        check(renderer.render(consumed).find("\x1b[96m") == std::string::npos &&
              consumed.getPlayer().getStatusCount() == 1, "Consumed cell remained highlighted or active shield was lost");
    }

    void controlBindings() {
        using Type = Command::Type;
        ConsoleInput input;
        auto move = input.commandForKey('W');
        check(move && move->type == Type::MOVE_UP && input.getKeyName(Type::END_TURN) == "SPACE",
              "Default key decoding and labels");

        const std::string custom = R"(move_up P
move_down T
move_left J
move_right K
end_turn E
inventory N
change_view C
main_menu X
save F
load L
ability_1 Z
ability_2 2
ability_3 3
ability_4 4
ability_5 5
ability_6 6
ability_7 7
ability_8 8
ability_9 9
)";
        std::istringstream customConfig(custom);
        check(input.loadBindings(customConfig), "Valid remapping was rejected");
        auto ability = input.commandForKey('z');
        check(ability && ability->type == Type::USE_ABILITY && ability->abilityIndex == 0, "Ability command payload");

        move = input.commandForKey('p');
        check(input.getKeyName(Type::USE_ABILITY, 0) == "Z" && !input.commandForKey('1') &&
              move && move->type == Type::MOVE_UP, "Bindings and labels disagree");

        const std::string invalidConfigs[] = {
            "",
            custom.substr(0, custom.find("ability_9")),
            custom + "move_up U\n",
            custom + "unknown U\n",
            custom + "extra\n",
            std::string(custom).replace(custom.find("move_down T"), 11, "move_down p"),
            std::string(custom).replace(custom.find("move_down T"), 11, "move_down ENTER")
        };
        for (const auto& invalid : invalidConfigs) {
            std::istringstream validConfig(custom);
            check(input.loadBindings(validConfig), "Cannot reload a valid configuration");
            std::istringstream invalidConfig(invalid);
            check(!input.loadBindings(invalidConfig), "Invalid controls file accepted");
            check(input.getKeyName(Type::MOVE_UP) == "W" && input.getKeyName(Type::MAIN_MENU) == "Q" &&
                  !input.commandForKey('p'), "Fallback left custom controls enabled");
        }
    }

    void clearEnemies(Game& game) {
        AbilityWorld& world = game;
        const GameField& field = game.getField();
        for (int y = 0; y < field.getHeight(); ++y) {
            for (int x = 0; x < field.getWidth(); ++x) {
                const Robot* robot = world.findRobotAt(x, y);
                if (robot && robot->getTeam() == Team::ENEMY) {
                    check(world.dealDamage(game.getPlayerId(), x, y, robot->getHealth()), "Enemy kill failed");
                }
            }
        }
        check(game.getStatus() == GameStatus::WON, "The last enemy must end the level");
    }

    void gameSaveRoundTrip() {
        const std::filesystem::path path = "test-game.save";
        GameSave saveFile(path);
        Game game(9, 7, std::make_unique<Teleport>());
        AbilityWorld& world = game;
        Robot& player = world.getAbilityCaster(game.getPlayerId());
        game.addRobot(2, 1, Team::ENEMY);
        game.addRobot(6, 2, Team::ENEMY, 2);
        game.addRobot(0, 6, Team::PLAYER);
        check(world.dealDamage(0, 2, 1, 100), "Set up a gap in robot IDs");
        player.gainExperience(210);
        check(game.upgradePlayerAbility(0) && game.learnPlayerAbility(std::make_unique<Heal>()), "Rank rewards");
        check(game.usePlayerAbility(0, 1, 5), "Move far enough to discover new map cells");
        game.processPlayerMove(1, 4);
        player.takeDamage(17);
        player.addStatus(std::make_unique<Burning>(3, 2));
        player.addStatus(std::make_unique<Shield>(9));
        player.getInventory().addItem(std::make_unique<AttackItem>());
        check(game.usePlayerItem(0), "Apply an active attack bonus");
        game.addFactory(7, 5, 2, 3);
        game.makeBarrier(8, 1);
        game.makeCellSlow(2, 3);
        game.addCellStatus(4, 4, std::make_unique<Burning>(2, 0));
        game.addCellStatus(4, 4, std::make_unique<ItemPickup>(ItemType::ENERGY));

        saveFile.save(game, GameMode::FIXED, 1, 42);
        player.getInventory().addItem(std::make_unique<HealthItem>());
        player.getInventory().addItem(std::make_unique<AttackItem>());
        saveFile.save(game, GameMode::FIXED, 1, 42);

        SavedGame saved = saveFile.load();
        Game& restored = saved.game;
        check(saved.mode == GameMode::FIXED && saved.level == 1 && saved.seed == 42, "Save metadata");
        check(Renderer().render(game) == Renderer().render(restored), "Different screen after loading");
        check(restored.isDiscovered(2, 0) && !restored.isVisible(2, 0) && restored.isFactoryAt(8, 6) &&
              !restored.getField().isWalkable(8, 1) && restored.getField().getMovementCost(2, 3) == 2,
              "Fog, terrain or factory changed");
        check(restored.getField().getRobotPosition(2) == std::pair<int, int>{6, 2} &&
              restored.getRobotById(2).getRank() == 2 && restored.getRobotById(3).getTeam() == Team::PLAYER,
              "NPC positions, identities or rank changed");
        expectThrow<std::out_of_range>([&] { restored.getRobotById(1); });
        const Status* burning = findStatus(restored.getPlayer(), StatusType::BURNING);
        check(burning && burning->getDamageSource() == 2 &&
              restored.getField().getCellStatus(4, 4, 0).getDamageSource() == 0 &&
              dynamic_cast<const ItemPickup&>(restored.getField().getCellStatus(4, 4, 1)).getItemType() ==
                  ItemType::ENERGY, "Burn attribution or cell item was lost");
        check(restored.getPlayer().getAbility(0).getEnergyCost() == 10 && restored.getPendingRankRewards() == 0 &&
              restored.getPlayer().getInventory().getItem(1).getType() == ItemType::ATTACK,
              "Upgrades, claimed rewards or inventory changed");

        check(restored.finishTurn() == GameStatus::IN_PROGRESS && restored.getTurn() == 2, "Resume the same turn");
        check(restored.finishTurn() == GameStatus::IN_PROGRESS && restored.getRobotById(4).getRank() == 3,
              "The factory schedule, rank or next robot ID changed");

        Campaign<FixedLevels> campaign(FixedLevels("levels.txt"));
        int levels = 0;
        auto result = campaign.resume(restored, saved.level, [&](Game& current, int level) {
            ++levels;
            if (level == 1) {
                check(current.getTurn() == 3 && current.getEnemiesRemaining() == 2,
                      "Resuming a campaign regenerated its current level");
            } else {
                check(current.getField().getWidth() == 8 && current.getTurn() == 1,
                      "The next fixed level did not start");
            }
            clearEnemies(current);
            return true;
        });
        check(result == CampaignResult::WON && levels == 2, "Continue from a loaded campaign");

        {
            std::ofstream corrupt(path, std::ios::app);
            corrupt << "extra";
        }
        expectThrow<std::runtime_error>([&] { saveFile.load(); });
        {
            std::ofstream corrupt(path);
            corrupt << "ROBOT_ARENA 1\n1 1 42\n9 7";
        }
        expectThrow<std::runtime_error>([&] { saveFile.load(); });
        check(game.getStatus() == GameStatus::IN_PROGRESS && game.getPlayer().getHealth() == 103 &&
              game.getTurn() == 1, "A failed load modified a running game");
        std::filesystem::remove(path);
    }

    void invalidFixedFactories() {
        const std::filesystem::path path = "test-factories.txt";
        {
            std::ofstream file(path);
            file << "6 6\n"
                    ".....E\n"
                    "......\n"
                    "..F...\n"
                    ".F....\n"
                    "......\n"
                    "......\n";
        }
        expectThrow<std::runtime_error>([&] { FixedLevels levels(path); });
        std::filesystem::remove(path);
    }

    void fixedCampaignAndPlayerState() {
        FixedLevels levels("levels.txt");
        check(levels.hasLevel(2) && !levels.hasLevel(3), "Level count must come from the file");
        Campaign<FixedLevels> campaign(std::move(levels));
        const Robot* firstPlayer = nullptr;
        const Ability* firstAbility = nullptr;
        int playedLevels = 0;

        auto result = campaign.run(std::make_unique<Teleport>(), [&](Game& game, int level) {
            ++playedLevels;
            const Robot& player = game.getPlayer();
            check(game.getTurn() == 1 && game.getMovementPointsLeft() == player.getSpeed(), "Fresh turn state");
            check(game.getField().getRobotPosition(game.getPlayerId()) == std::pair<int, int>{1, 1},
                  "Player was not moved to the new spawn");

            if (level == 1) {
                check(game.getField().getWidth() == 9 && !game.getField().isWalkable(2, 1), "Fixed map one");
                firstPlayer = &player;
                firstAbility = &player.getAbility(0);
                Robot& robot = static_cast<AbilityWorld&>(game).getAbilityCaster(game.getPlayerId());
                robot.gainExperience(210);
                check(game.upgradePlayerAbility(0), "Upgrade teleport");
                check(game.learnPlayerAbility(std::make_unique<RangedAttack>()), "Learn second ability");
                check(game.usePlayerAbility(0, 1, 4), "Teleport to the health pickup");
                check(player.getInventory().getItemCount() == 1 && player.getEnergy() == 40, "Level one setup");
                robot.takeDamage(17);
                robot.addStatus(std::make_unique<Burning>(3));
                game.addRobot(0, 0, Team::PLAYER);
                check(game.isDiscovered(0, 6), "First level discovery");
            } else {
                check(game.getField().getWidth() == 8 && !game.isDiscovered(0, 6), "Fixed map two and fresh fog");
                check(player.getRank() == 3 && player.getExperience() == 85 && player.getHealth() == 103,
                      "Player progress was lost");
                check(&player == firstPlayer && &player.getAbility(0) == firstAbility &&
                      player.getAbility(0).getEnergyCost() == 10 && player.hasAbility(AbilityType::RANGED_ATTACK),
                      "Original player and ability instances must survive");
                check(player.getEnergy() == 0 && player.getStatusCount() == 0, "Temporary player state survived");
                check(player.getInventory().getItemCount() == 1 && game.getPendingRankRewards() == 0,
                      "Inventory or claimed rank rewards were lost");
                check(!game.getField().getRobotAt(0, 0), "Ally carried over from the previous level");
            }
            clearEnemies(game);
            return true;
        });
        check(result == CampaignResult::WON && playedLevels == 2, "Fixed campaign victory");
    }

    void randomCampaigns() {
        Campaign<RandomLevels<5>> finite(RandomLevels<5>{});
        int playedLevels = 0;
        auto result = finite.run(nullptr, [&](Game& game, int level) {
            ++playedLevels;
            const GameField& field = game.getField();
            int statusCells = 0;
            for (int y = 0; y < field.getHeight(); ++y) {
                for (int x = 0; x < field.getWidth(); ++x) {
                    if (field.getCellStatusCount(x, y) > 0) {
                        check(field.isWalkable(x, y) && !field.getRobotAt(x, y), "Invalid status location");
                        ++statusCells;
                    }
                    auto id = field.getRobotAt(x, y);
                    if (id && *id != game.getPlayerId()) {
                        check(game.getRobotById(*id).getRank() == level, "Wrong enemy rank for random level");
                    }
                }
            }
            check(statusCells == 4 + 2 * (level - 1), "Status cells must increase with difficulty");
            clearEnemies(game);
            return true;
        });
        check(result == CampaignResult::WON && playedLevels == 5, "Finite random campaign victory");

        Campaign<RandomLevels<0>> endless(RandomLevels<0>{});
        playedLevels = 0;
        result = endless.run(nullptr, [&](Game& game, int level) {
            ++playedLevels;
            if (level < 7) {
                clearEnemies(game);
            } else {
                Robot& player = static_cast<AbilityWorld&>(game).getAbilityCaster(game.getPlayerId());
                player.takeDamage(player.getHealth() - 1);
                player.addStatus(std::make_unique<Burning>(1));
                check(game.finishTurn() == GameStatus::LOST, "Endless campaign defeat");
            }
            return true;
        });
        check(result == CampaignResult::LOST && playedLevels == 7, "Endless did not continue until defeat");

        result = endless.run(std::make_unique<Heal>(), [](Game& game, int level) {
            check(level == 1 && game.getPlayer().getRank() == 1 && game.getPlayer().getExperience() == 0 &&
                  game.getPlayer().getEnergy() == game.getPlayer().getMaxEnergy(), "New game was not fresh");
            return false;
        });
        check(result == CampaignResult::MENU, "Quit must return to the menu");
    }
}

int main() {
    const std::pair<const char*, void(*)()> tests[] = {
        {"stable IDs, destruction, placement rollback", stableIdsAndDeath},
        {"damage, experience, melee victory", damageAndVictory},
        {"defeat, final screen, active caster lifetime", defeatAndCasterLifetime},
        {"NPC order with ID holes, original ally rules", originalOrderAndAllies},
        {"676 factory layouts, removal, spawn IDs", factories},
        {"movement, costs, visibility, existing teleport", movementAndVisibility},
        {"Heal, RangedAttack, energy, ranged victory", abilities},
        {"AreaAttack, multiple deaths, energy, area victory", areaAttack},
        {"Teleport, invalid targets, energy, visibility", teleportAbility},
        {"rank rewards, learning, duplicates, multiple ranks", rankRewards},
        {"all four upgrade effects, teleport minimum cost", upgradedAbilityEffects},
        {"rank rewards from combat, victory, defeat", rewardsFromCombat},
        {"status stacking, duration, overload consumption", statusStackingAndLifetime},
        {"shield absorption, burning, independent expiry", shieldsAndBurning},
        {"slow movement, overload attempts, shielded abilities", statusMovementAndAbilities},
        {"cell effects, cloning, removal, re-entry", cellStatusConsumption},
        {"enemy slow, environmental death, victory and defeat", statusDeathsAndEnemyMovement},
        {"cell generation frequencies, occupancy, fog and status UI", generatedCellsAndVisibility},
        {"AreaAttack overload, RangedAttack burning, shielded and lethal hits", attackStatusEffects},
        {"overheal shields, full HP, upgrades, energy and overload", overhealShields},
        {"burning kill XP, rank rewards, source merging and defeat", burningKillAttribution},
        {"inventory ownership, three items, consumption and slots", inventoryItems},
        {"item limits, status restrictions, attack duration and rank", itemLimitsAndAttackDuration},
        {"pickup status, player identity, NPCs and mixed cells", itemPickupOnlyForPlayer},
        {"inventory through movement, teleport, enemy movement and turns", inventoryGameEntryPoints},
        {"four display modes, colors, symbols and read-only rendering", displayModes},
        {"display modes preserve fog, discovered terrain and cell updates", displayVisibilityAndCellChanges},
        {"custom display symbols, colors, fog and invalid files", customDisplay},
        {"numeric limits and rank rules", numericLimitsAndExperience},
        {"control file, remapping, duplicate rejection and default fallback", controlBindings},
        {"save round trip, campaign resume and corrupted files", gameSaveRoundTrip},
        {"reject overlapping factories in a fixed level", invalidFixedFactories},
        {"fixed campaign, player instance and level transition", fixedCampaignAndPlayerState},
        {"random campaign difficulty, endless defeat and new game", randomCampaigns}
    };
    for (const auto& [name, run] : tests) {
        try { run(); std::cout << "PASS: " << name << '\n'; }
        catch (const std::exception& error) {
            std::cerr << "FAIL: " << name << ": " << error.what() << '\n';
            return 1;
        }
    }
}
