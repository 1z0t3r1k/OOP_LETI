#include "FilePalette.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

FilePalette::FilePalette(std::istream& input) {
    constexpr std::array<std::string_view, modeCount> modes{"standard", "enemies", "walls", "statuses"};
    constexpr std::array<std::string_view, cellCount> cells{"unknown", "empty",   "player", "ally",  "enemy",
                                                            "wall",    "factory", "slow",   "status"};

    std::string line;
    int lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        std::istringstream row(line);
        std::string modeName;
        if (!(row >> modeName)) {
            continue;
        }

        std::string cellName, symbol, extra;
        int color;
        if (!(row >> cellName >> symbol >> color) || row >> extra || symbol.size() != 1 || symbol[0] < '!' ||
            symbol[0] > '~' || (color != 0 && (color < 30 || color > 37) && (color < 90 || color > 97))) {
            throw std::runtime_error("Invalid display.txt entry at line " + std::to_string(lineNumber) + ".");
        }

        auto mode = std::find(modes.begin(), modes.end(), modeName);
        auto cell = std::find(cells.begin(), cells.end(), cellName);
        if (mode == modes.end() || cell == cells.end()) {
            throw std::runtime_error("Unknown display mode or cell at line " + std::to_string(lineNumber) + ".");
        }

        CellStyle& style = styles[mode - modes.begin()][cell - cells.begin()];
        if (style.symbol != '\0') {
            throw std::runtime_error("Duplicate display.txt entry at line " + std::to_string(lineNumber) + ".");
        }
        style = {symbol[0], color};
    }

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Cannot read display.txt.");
    }
    for (const auto& mode : styles) {
        for (const auto& style : mode) {
            if (style.symbol == '\0') {
                throw std::runtime_error("display.txt must define each cell type in every display mode.");
            }
        }
    }
}

CellStyle FilePalette::getStyle(DisplayMode mode, CellView cell) const {
    return styles[static_cast<std::size_t>(mode)][static_cast<std::size_t>(cell)];
}

const char* FilePalette::getModeName(DisplayMode mode) const {
    constexpr const char* names[] = {"Standard", "Enemies", "Walls", "Status cells"};
    return names[static_cast<std::size_t>(mode)];
}
