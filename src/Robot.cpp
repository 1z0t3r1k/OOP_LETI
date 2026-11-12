//
// Created by user on 10.10.2026.
//

#include "Robot.h"
#include "GameConstants.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

Robot::Robot(int maxHealth, int attack, int maxEnergy, int experienceToNextRank, Team team,
             bool withInventory)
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
    if (withInventory) {
        if (team != Team::PLAYER) {
            throw std::invalid_argument("Enemy cannot have an inventory");
        }
        inventory = std::make_unique<Inventory>();
    }
}

void Robot::takeDamage(int damage) {
    if (damage <= 0) {
        throw std::invalid_argument("Damage must be positive");
    }

    for (auto& status : statuses) {
        damage = status->absorbDamage(damage);
    }
    removeExpiredStatuses();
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
        target.takeDamage(getAttack());
    }
}

void Robot::gainExperience(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Experience amount must be positive");
    }

    const int newExperience = experience + amount;
    const int gainedRanks = newExperience / experienceToNextRank;
    const int maximum = std::numeric_limits<int>::max();

    rank += gainedRanks;
    maxHealth += gainedRanks * GameConstants::HEALTH_PER_RANK;
    attack += gainedRanks * GameConstants::ATTACK_PER_RANK;
    maxEnergy += gainedRanks * GameConstants::ENERGY_PER_RANK;
    if (gainedRanks > 0) {
        health = maxHealth;
    }
    experience = newExperience % experienceToNextRank;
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

bool Robot::hasAbility(AbilityType type) const {
    for (const auto& ability : abilities) {
        if (ability->getType() == type) {
            return true;
        }
    }
    return false;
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

bool Robot::addStatus(std::unique_ptr<Status> status) {
    if (!status) {
        throw std::invalid_argument("Status cannot be null");
    }
    if (!isAlive() || status->isExpired()) {
        return false;
    }
    if (!status->onApply(*this)) {
        return false;
    }
    if (status->isExpired()) {
        return true;
    }
    for (auto& current : statuses) {
        if (current->getType() == status->getType()) {
            current->merge(*status);
            return true;
        }
    }
    statuses.push_back(std::move(status));
    return true;
}

bool Robot::canMove() const {
    if (!isAlive()) {
        return false;
    }
    for (const auto& status : statuses) {
        if (!status->allowsMovement()) {
            return false;
        }
    }
    return true;
}

bool Robot::tryUseAbility() {
    if (!isAlive()) {
        return false;
    }
    bool allowed = true;
    for (auto& status : statuses) {
        if (!status->onAbilityAttempt()) {
            allowed = false;
        }
    }
    removeExpiredStatuses();
    return allowed;
}

std::optional<std::size_t> Robot::processStatusesAtTurnEnd() {
    if (!isAlive()) {
        return std::nullopt;
    }
    int damage = 0;
    std::optional<std::size_t> damageSource;
    for (auto& status : statuses) {
        int statusDamage = status->onTurnEnd();
        damage += statusDamage;
        if (statusDamage > 0) {
            damageSource = status->getDamageSource();
        }
    }
    removeExpiredStatuses();
    if (damage > 0) {
        takeDamage(damage);
    }
    return damageSource;
}

void Robot::removeExpiredStatuses() {
    std::size_t index = 0;

    while (index < statuses.size()) {
        if (statuses[index]->isExpired()) {
            statuses.erase(statuses.begin() + index);
        } else {
            ++index;
        }
    }
}

int Robot::getAttackBonus() const {
    int bonus = 0;
    for (const auto& status : statuses) {
        bonus += status->getAttackBonus();
    }
    return bonus;
}

int Robot::getAttackBoostTurnsLeft() const {
    for (const auto& status : statuses) {
        if (status->getType() == StatusType::ATTACK_BOOST) {
            return status->getValue();
        }
    }
    return 0;
}

Inventory& Robot::getInventory() {
    if (!inventory) {
        throw std::logic_error("Robot has no inventory");
    }
    return *inventory;
}

const Inventory& Robot::getInventory() const {
    if (!inventory) {
        throw std::logic_error("Robot has no inventory");
    }
    return *inventory;
}
