#include "StandardPalette.h"

#include <array>
#include <cstddef>

CellStyle StandardPalette::getStyle(DisplayMode mode, CellView cell) const {
    constexpr std::array<char, static_cast<std::size_t>(CellView::COUNT)> symbols{'?', '.', 'P', 'P', 'E',
                                                                                  '#', 'F', '~', '*'};
    char symbol = symbols[static_cast<std::size_t>(cell)];
    int color = 0;
    if (mode == DisplayMode::ENEMIES && cell == CellView::ENEMY) {
        color = 91;
    } else if (mode == DisplayMode::WALLS && (cell == CellView::WALL || cell == CellView::FACTORY)) {
        color = 93;
    } else if (mode == DisplayMode::STATUSES && cell == CellView::STATUS) {
        color = 96;
    }
    return {symbol, color};
}

const char* StandardPalette::getModeName(DisplayMode mode) const {
    constexpr const char* names[] = {"Standard", "Enemies (red)", "Walls (yellow)", "Status cells (cyan)"};
    return names[static_cast<std::size_t>(mode)];
}
