//
// Created by user on 11.10.2026.
//

#include "Renderer.h"
#include "FilePalette.h"

template <class Palette> void Renderer<Palette>::nextMode() {
    switch (mode) {
        case DisplayMode::STANDARD:
            mode = DisplayMode::ENEMIES;
            break;
        case DisplayMode::ENEMIES:
            mode = DisplayMode::WALLS;
            break;
        case DisplayMode::WALLS:
            mode = DisplayMode::STATUSES;
            break;
        case DisplayMode::STATUSES:
        case DisplayMode::COUNT:
            mode = DisplayMode::STANDARD;
            break;
    }
}

template <class Palette> const char* Renderer<Palette>::getModeName() const {
    return palette.getModeName(mode);
}

template <class Palette> CellView Renderer<Palette>::getCellView(const Game& game, int x, int y, bool visible) const {
    const GameField& field = game.getField();
    if (!visible && !game.isDiscovered(x, y)) {
        return CellView::UNKNOWN;
    }
    if (game.isFactoryAt(x, y)) {
        return CellView::FACTORY;
    }
    if (!field.isWalkable(x, y)) {
        return CellView::WALL;
    }

    if (visible) {
        if (auto robotId = field.getRobotAt(x, y)) {
            if (*robotId == game.getPlayerId()) {
                return CellView::PLAYER;
            }
            return game.getRobotById(*robotId).getTeam() == Team::PLAYER ? CellView::ALLY : CellView::ENEMY;
        }
        if (field.getCellStatusCount(x, y) > 0) {
            return CellView::STATUS;
        }
    }
    if (field.getMovementCost(x, y) > 1) {
        return CellView::SLOW;
    }
    return visible ? CellView::EMPTY : CellView::UNKNOWN;
}

template <class Palette> std::string Renderer<Palette>::renderCell(const Game& game, int x, int y) const {
    bool visible = game.isVisible(x, y);
    CellStyle style = palette.getStyle(mode, getCellView(game, x, y, visible));
    if (mode == DisplayMode::STATUSES && visible && game.getField().getCellStatusCount(x, y) > 0) {
        style.color = palette.getStyle(mode, CellView::STATUS).color;
    }
    std::string symbol(1, style.symbol);
    if (style.color == 0) {
        return symbol;
    }
    return "\x1b[" + std::to_string(style.color) + "m" + symbol + "\x1b[0m";
}

template <class Palette> std::string Renderer<Palette>::makeBar(int current, int maximum) const {
    const int barWidth = 10;

    int filled = maximum > 0 ? static_cast<int>(static_cast<long long>(current) * barWidth / maximum) : 0;

    return "[" + std::string(filled, '#') + std::string(barWidth - filled, '-') + "]";
}

template <class Palette> std::string Renderer<Palette>::render(const Game& game) const {
    const GameField& field = game.getField();
    const Robot& player = game.getPlayer();

    std::string result;

    result += "\n";
    result += "========== Robot Arena ==========\n";
    result += " TURN: " + std::to_string(game.getTurn()) + "\n";
    result += " VIEW: " + std::string(getModeName()) + "\n\n";

    result += "+";
    result.append(field.getWidth(), '-');
    result += "+\n";

    for (int y = 0; y < field.getHeight(); y++) {
        result += "|";

        for (int x = 0; x < field.getWidth(); x++) {
            result += renderCell(game, x, y);
        }

        result += "|\n";
    }

    result += "+";
    result.append(field.getWidth(), '-');
    result += "+\n\n";

    // Характеристики игрока
    result += "========== PLAYER ==============\n";

    result += " HP:     " + makeBar(player.getHealth(), player.getMaxHealth()) + " " +
              std::to_string(player.getHealth()) + "/" + std::to_string(player.getMaxHealth()) + "\n";

    result += " ENERGY: " + makeBar(player.getEnergy(), player.getMaxEnergy()) + " " +
              std::to_string(player.getEnergy()) + "/" + std::to_string(player.getMaxEnergy()) + "\n";

    result += " RANK:   " + std::to_string(player.getRank()) + "\n";

    result += " XP:     " + std::to_string(player.getExperience()) + "/" +
              std::to_string(player.getExperienceToNextRank()) + "\n";

    result += " ATTACK: " + std::to_string(player.getAttack()) + "\n";
    if (player.getAttackBoostTurnsLeft() > 0) {
        result += " ATTACK BONUS: +" + std::to_string(player.getAttackBonus()) + " (" +
                  std::to_string(player.getAttackBoostTurnsLeft()) + " turns)\n";
    }
    if (player.hasInventory()) {
        result += " INVENTORY: " + std::to_string(player.getInventory().getItemCount()) + " items\n";
    }

    result +=
        " MOVEMENT: " + std::to_string(game.getMovementPointsLeft()) + "/" + std::to_string(player.getSpeed()) + "\n";

    result += " ENEMIES LEFT: " + std::to_string(game.getEnemiesRemaining()) + "\n";
    result += " STATUSES:";
    if (player.getStatusCount() == 0) {
        result += " None";
    }
    for (std::size_t i = 0; i < player.getStatusCount(); ++i) {
        const Status& effect = player.getStatus(i);
        result += " " + std::string(effect.getName()) + " (" + std::to_string(effect.getValue()) + ")";
    }
    result += "\n ";
    result += palette.getStyle(mode, CellView::STATUS).symbol;
    result += " - Cell with statuses\n";

    result += "================================\n";

    result += "\nEVENT: ";

    if (game.getLastEvent().empty()) {
        result += "None";
    } else {
        result += game.getLastEvent();
    }

    result += '\n';

    return result;
}

template class Renderer<StandardPalette>;
template class Renderer<FilePalette>;
