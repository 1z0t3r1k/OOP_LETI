//
// Created by user on 10.10.2026.
//

#include "Robot.h"
#include "GameConstants.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

Robot::Robot(int maxHealth, int attack, int maxEnergy, int experienceToNextRank, Team team)
    : health(maxHealth),
      maxHealth(maxHealth),
      attack(attack),
      energy(maxEnergy),
      maxEnergy(maxEnergy),
      experience(0),
      experienceToNextRank(experienceToNextRank),
      rank(1),
      team(team),
      visibilityRange(GameConstants::VISIBILITY_RANGE),
      speed(team == Team::PLAYER ? GameConstants::PLAYER_SPEED : GameConstants::ENEMY_SPEED) {
    if (maxHealth <= 0) {
        throw std::invalid_argument("Max health must be positive");
    }

    if (attack <= 0) {
        throw std::invalid_argument("Attack must be positive");
    }

    if (maxEnergy < 0) {
        throw std::invalid_argument("Max energy cannot be negative");
    }

    if (experienceToNextRank <= 0) {
        throw std::invalid_argument("Experience threshold must be positive");
    }
}

void Robot::takeDamage(int damage) {
    if (damage <= 0) {
        throw std::invalid_argument("Damage must be positive");
    }

    health = std::clamp(health - damage, 0, maxHealth);
}

void Robot::heal(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Heal amount must be positive");
    }

    if (health == 0) {
        return;
    }

    health = static_cast<int>(std::clamp(static_cast<long long>(health) + amount, 0LL,
                                        static_cast<long long>(maxHealth)));
}

void Robot::interactWith(Robot& target) {
    if (team == target.getTeam()) {
        target.heal(GameConstants::HEAL_AMOUNT);
    } else {
        target.takeDamage(attack);
    }
}

void Robot::gainExperience(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Experience amount must be positive");
    }

    const long long newExperience = static_cast<long long>(experience) + amount;
    const long long gainedRanks = newExperience / experienceToNextRank;
    const int maximum = std::numeric_limits<int>::max();
    if (gainedRanks > maximum - rank ||
        gainedRanks * GameConstants::HEALTH_PER_RANK > maximum - maxHealth ||
        gainedRanks * GameConstants::ATTACK_PER_RANK > maximum - attack ||
        gainedRanks * GameConstants::ENERGY_PER_RANK > maximum - maxEnergy) {
        throw std::overflow_error("Robot rank or characteristics overflow");
    }

    rank += static_cast<int>(gainedRanks);
    maxHealth += static_cast<int>(gainedRanks * GameConstants::HEALTH_PER_RANK);
    attack += static_cast<int>(gainedRanks * GameConstants::ATTACK_PER_RANK);
    maxEnergy += static_cast<int>(gainedRanks * GameConstants::ENERGY_PER_RANK);
    if (gainedRanks > 0) {
        health = maxHealth;
    }
    experience = static_cast<int>(newExperience % experienceToNextRank);
}

bool Robot::isAlive() const {
    return health > 0;
}

void Robot::restoreEnergy(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Energy amount must be positive");
    }

    if (!isAlive()) {
        return;
    }

    energy = static_cast<int>(std::clamp(static_cast<long long>(energy) + amount, 0LL,
                                        static_cast<long long>(maxEnergy)));
}

void Robot::addAbility(std::unique_ptr<Ability> ability) {
    if (!ability) {
        throw std::invalid_argument("Ability cannot be null");
    }

    abilities.push_back(std::move(ability));
}

Ability& Robot::getAbility(std::size_t index) {
    return *abilities.at(index);
}

const Ability& Robot::getAbility(std::size_t index) const {
    return *abilities.at(index);
}

std::size_t Robot::getAbilityCount() const {
    return abilities.size();
}

bool Robot::spendEnergy(int amount) {
    if (amount < 0 || amount > energy) {
        return false;
    }

    energy -= amount;
    return true;
}
