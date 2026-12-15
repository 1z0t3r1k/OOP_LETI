#ifndef LB1_GAMESAVE_H
#define LB1_GAMESAVE_H

#include "SavedGame.h"

#include <filesystem>
#include <iosfwd>

class GameSave {
private:
    std::filesystem::path path;

    void require(bool valid) const;
    void writeGame(std::ostream& out, const Game& game) const;
    Game readGame(std::istream& in) const;
    void writeRobot(std::ostream& out, const Robot& robot) const;
    std::unique_ptr<Robot> readRobot(std::istream& in, bool isPlayer) const;
    void writeAbility(std::ostream& out, const Ability& ability) const;
    std::unique_ptr<Ability> readAbility(std::istream& in) const;
    void writeStatus(std::ostream& out, const Status& status) const;
    std::unique_ptr<Status> readStatus(std::istream& in) const;

public:
    explicit GameSave(std::filesystem::path path);
    void save(const Game& game, GameMode mode, int level, unsigned seed) const;
    SavedGame load() const;
};

#endif
