#ifndef LB1_SAVEDGAME_H
#define LB1_SAVEDGAME_H

#include "Game.h"

enum class GameMode { FIXED = 1, RANDOM, ENDLESS };

struct SavedGame {
    GameMode mode;
    int level;
    unsigned seed;
    Game game;
};

#endif
