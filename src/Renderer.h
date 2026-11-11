//
// Created by user on 11.10.2026.
//

#ifndef LB1_RENDERER_H
#define LB1_RENDERER_H

#include <string>
#include "Game.h"

class Renderer {
private:
    std::string makeBar(int current, int maximum) const;

public:
    std::string render(const Game &game) const;
};

#endif
