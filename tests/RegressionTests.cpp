#include "AbilityContext.h"
#include "AbilityWorld.h"
#include "AreaAttack.h"
#include "Game.h"
#include "GameConstants.h"
#include "Heal.h"
#include "RangedAttack.h"
#include "Renderer.h"
#include "Teleport.h"

#include <climits>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {
    void check(bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    }

    template<class E, class F>
    void expectThrow(F action) {
        try { action(); }
        catch (const E&) { return; }
        throw std::runtime_error("Expected exception was not thrown");
    }

    // Observe robot destruction through an owned ability, without exposing Game internals.
    class TrackedAbility final : public Ability {
        int& destroyed;
    public:
        explicit TrackedAbility(int& destroyed) : destroyed(destroyed) {}
        ~TrackedAbility() override { ++destroyed; }
        const char* getName() const override { return "test lifetime"; }
        int getEnergyCost() const override { return 0; }
        bool requiresTarget() const override { return false; }
        bool apply(AbilityContext&, int, int) override { return false; }
        void upgrade() override {}
    };

    // A test double to exercise the caster's lifetime, not a new gameplay ability.
    class SelfDamageAbility final : public Ability {
    public:
        const char* getName() const override { return "test self damage"; }
        int getEnergyCost() const override { return 5; }
        bool requiresTarget() const override { return false; }
        bool apply(AbilityContext& context, int, int) override {
            auto [x, y] = context.getCasterPosition();
            return context.dealDamage(x, y, INT_MAX);
        }
        void upgrade() override {}
    };

    void stableIdsAndDeath() {
        int destroyed = 0;
        Game game(30, 30);
        AbilityWorld& world = game;
        game.addRobot(2, 1, Team::ENEMY); // 1
        game.addRobot(20, 20, Team::ENEMY); // 2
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
        check(game.getEnemiesRemaining() == 32, "Failed placement left a ghost robot");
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
        game.addRobot(9, 9, Team::ENEMY); // Make a hole before the next two IDs.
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
        check(allies.getEnemiesRemaining() == 1, "Original ally counting changed");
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
                game.addRobot(1, 3, Team::PLAYER); // Preserve the starting layout.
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
        blocked.finishTurn(); // Failed factory must not leave a factory/position mismatch.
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
        check(!game.usePlayerAbility(0, 999, 999), "Heal at full health");
        check(player.getEnergy() == 50, "Failed heal spent energy");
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

        game.addRobot(2,1,Team::ENEMY); // New ID must remain distinct after the ranged kill.
        player.restoreEnergy(50);
        player.getAbility(1).upgrade();
        check(game.usePlayerAbility(1,2,1), "Upgraded ranged attack");
        check(game.getRobotById(4).getHealth() == 10, "Ranged upgrade amount");

        Game ranks(10,10);
        AbilityWorld& rankWorld = ranks;
        ranks.addRobot(9,9,Team::PLAYER); // Keep the game active through all four kills.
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
        expectThrow<std::overflow_error>([&] { robot.gainExperience(100); });
        check(robot.getRank() == 1 && robot.getExperience() == 0, "Partial XP update on overflow");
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
        {"numeric limits and rank rules", numericLimitsAndExperience}
    };
    for (const auto& [name, run] : tests) {
        try { run(); std::cout << "PASS: " << name << '\n'; }
        catch (const std::exception& error) {
            std::cerr << "FAIL: " << name << ": " << error.what() << '\n';
            return 1;
        }
    }
}
