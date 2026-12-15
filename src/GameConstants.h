//
// Created by user on 11.10.2026.
//

#pragma once

namespace GameConstants {
    // Field
    constexpr int MIN_FIELD_SIZE = 5;
    constexpr int MAX_FIELD_SIZE = 30;

    // Player
    constexpr int PLAYER_HEALTH = 100;
    constexpr int PLAYER_ATTACK = 20;
    constexpr int PLAYER_ENERGY = 50;
    constexpr int VISIBILITY_RANGE = 2;
    constexpr int PLAYER_SPEED = 3;

    // Enemy
    constexpr int ENEMY_HEALTH = 50;
    constexpr int ENEMY_ATTACK = 10;
    constexpr int ENEMY_ENERGY = 50;
    constexpr int ENEMY_SPEED = 2;

    // Game rules
    constexpr int RANDOM_LEVEL_COUNT = 5;
    constexpr int INITIAL_XP_THRESHOLD = 100;
    constexpr int XP_PER_KILL = 25;
    constexpr int ENERGY_RESTORE = 5;
    constexpr int HEAL_AMOUNT = 10;

    // Rank bonuses
    constexpr int HEALTH_PER_RANK = 10;
    constexpr int ATTACK_PER_RANK = 2;
    constexpr int ENERGY_PER_RANK = 5;

    // Heal Ability
    constexpr int ABILITY_HEAL_AMOUNT = 20;
    constexpr int HEAL_ENERGY_COST = 15;
    constexpr int HEAL_UPGRADE_AMOUNT = 10;

    // Ranged Attack
    constexpr int RANGED_ATTACK_DAMAGE = 30;
    constexpr int RANGED_ATTACK_RANGE = 3;
    constexpr int RANGED_ATTACK_ENERGY_COST = 15;
    constexpr int RANGED_ATTACK_UPGRADE_DAMAGE = 10;

    constexpr int RANGED_ATTACK_BURNING_DURATION = 3;

    // Area Attack
    constexpr int AREA_ATTACK_RANGE = 1;
    constexpr int AREA_ATTACK_DAMAGE = 20;
    constexpr int AREA_ATTACK_ENERGY_COST = 15;
    constexpr int AREA_ATTACK_UPGRADE_RANGE = 1;

    // Teleport
    constexpr int TELEPORT_RANGE = 5;
    constexpr int TELEPORT_ENERGY_COST = 15;
    constexpr int TELEPORT_UPGRADE_ENERGY_REDUCTION = 5;
    constexpr int TELEPORT_MIN_ENERGY_COST = 1;

    // Cell statuses
    constexpr int BURNING_DAMAGE = 5;
    constexpr int CELL_BURNING_DURATION = 3;
    constexpr int CELL_SHIELD_STRENGTH = 20;
    constexpr int CELL_NO_STATUS_CHANCE = 70;
    constexpr int CELL_ONE_STATUS_CHANCE = 25;
    // Inventory
    constexpr int ITEM_HEAL_AMOUNT = 30;
    constexpr int ITEM_ENERGY_AMOUNT = 20;
    constexpr int ITEM_ATTACK_BONUS = 10;
    constexpr int ITEM_ATTACK_DURATION = 3;
} // namespace GameConstants
