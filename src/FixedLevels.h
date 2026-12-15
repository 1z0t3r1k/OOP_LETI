#ifndef LB1_FIXEDLEVELS_H
#define LB1_FIXEDLEVELS_H

#include "Game.h"

#include <filesystem>

class FixedLevels {
private:
    std::vector<std::vector<std::string>> levels;

public:
    explicit FixedLevels(const std::filesystem::path& path);

    bool hasLevel(int level) const;
    std::pair<int, int> getLevelSize(int level) const;
    void setupLevel(Game& game, int level) const;
};

#endif
