#ifndef LB1_ROBOT_H
#define LB1_ROBOT_H
#include "Ability.h"
#include "Status.h"
#include "Inventory.h"

#include <memory>
#include <vector>

enum class Team { PLAYER, ENEMY };

class Robot {
private:
    friend class GameSave;

    int health;
    int maxHealth;
    int attack;
    int energy;
    int maxEnergy;
    int experience;
    int experienceToNextRank;
    int rank;
    int visibilityRange;
    int speed;
    Team team;
    std::vector<std::unique_ptr<Ability>> abilities;
    std::vector<std::unique_ptr<Status>> statuses;
    std::unique_ptr<Inventory> inventory;

    void removeExpiredStatuses();

public:
    Robot(int maxHealth, int attack, int maxEnergy, int experienceToNextRank, Team team, bool withInventory = false);

    void takeDamage(int damage);
    void heal(int amount);
    void interactWith(Robot& target);
    void gainExperience(int amount);
    void restoreEnergy(int amount);
    bool spendEnergy(int amount);
    void resetForNextLevel();
    bool isAlive() const;

    void addAbility(std::unique_ptr<Ability> ability);
    bool hasAbility(AbilityType type) const;
    bool addStatus(std::unique_ptr<Status> status);
    bool hasInventory() const { return inventory != nullptr; }
    Inventory& getInventory();
    const Inventory& getInventory() const;
    bool canMove() const;
    bool tryUseAbility();
    std::optional<std::size_t> processStatusesAtTurnEnd();
    std::size_t getStatusCount() const { return statuses.size(); }
    const Status& getStatus(std::size_t index) const { return *statuses.at(index); }

    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    int getAttack() const { return attack + getAttackBonus(); }
    int getAttackBonus() const;
    int getAttackBoostTurnsLeft() const;
    int getEnergy() const { return energy; }
    int getMaxEnergy() const { return maxEnergy; }
    int getExperience() const { return experience; }
    int getExperienceToNextRank() const { return experienceToNextRank; }
    int getRank() const { return rank; }
    Team getTeam() const { return team; }
    Ability& getAbility(std::size_t index);
    const Ability& getAbility(std::size_t index) const;
    std::size_t getAbilityCount() const;
    int getVisibilityRange() const { return visibilityRange; }
    int getSpeed() const { return speed; }
};

#endif // LB1_ROBOT_H
