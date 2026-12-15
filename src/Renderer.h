//
// Created by user on 11.10.2026.
//

#ifndef LB1_RENDERER_H
#define LB1_RENDERER_H

#include "Game.h"
#include "StandardPalette.h"

#include <string>
#include <utility>

template <class Palette = StandardPalette> class Renderer {
private:
    Palette palette;
    DisplayMode mode = DisplayMode::STANDARD;

    std::string makeBar(int current, int maximum) const;
    CellView getCellView(const Game& game, int x, int y, bool visible) const;
    std::string renderCell(const Game& game, int x, int y) const;

public:
    explicit Renderer(Palette palette = {})
        : palette(std::move(palette)) {}

    void nextMode();
    DisplayMode getMode() const { return mode; }
    const char* getModeName() const;
    std::string render(const Game& game) const;
};

#endif
