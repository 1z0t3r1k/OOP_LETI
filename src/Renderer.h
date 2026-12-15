//
// Created by user on 11.10.2026.
//

#ifndef LB1_RENDERER_H
#define LB1_RENDERER_H

#include <string>
#include "Game.h"

enum class DisplayMode { STANDARD, ENEMIES, WALLS, STATUSES };

class Renderer {
private:
    DisplayMode mode = DisplayMode::STANDARD;

    std::string makeBar(int current, int maximum) const;
    std::string renderCell(const Game& game, int x, int y) const;

public:
    void nextMode();
    DisplayMode getMode() const { return mode; }
    const char* getModeName() const;
    std::string render(const Game &game) const;
};

#endif
