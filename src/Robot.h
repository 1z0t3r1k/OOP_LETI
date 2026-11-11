#ifndef LB1_ROBOT_H
#define LB1_ROBOT_H
#include "Ability.h"

#include <memory>
#include <vector>

enum class Team { PLAYER, ENEMY };

class Robot {
private:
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

public:
    Robot(int maxHealth, int attack, int maxEnergy, int experienceToNextRank, Team team);

    void takeDamage(int damage);
    void heal(int amount);
    void interactWith(Robot& target);
    void gainExperience(int amount);
    void restoreEnergy(int amount);
    bool spendEnergy(int amount);
    bool isAlive() const;

    void addAbility(std::unique_ptr<Ability> ability);
    bool hasAbility(AbilityType type) const;



    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    int getAttack() const { return attack; }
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
