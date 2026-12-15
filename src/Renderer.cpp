//
// Created by user on 11.10.2026.
//


#include "Renderer.h"

void Renderer::nextMode() {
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
            mode = DisplayMode::STANDARD;
            break;
    }
}

const char* Renderer::getModeName() const {
    switch (mode) {
        case DisplayMode::STANDARD:
            return "Standard";
        case DisplayMode::ENEMIES:
            return "Enemies (red)";
        case DisplayMode::WALLS:
            return "Walls (yellow)";
        case DisplayMode::STATUSES:
            return "Status cells (cyan)";
    }
    return "Unknown";
}

std::string Renderer::renderCell(const Game& game, int x, int y) const {
    const GameField& field = game.getField();
    bool visible = game.isVisible(x, y);
    char symbol = '?';

    if (!visible) {
        if (game.isDiscovered(x, y)) {
            if (game.isFactoryAt(x, y)) {
                symbol = 'F';
            } else if (!field.isWalkable(x, y)) {
                symbol = '#';
            } else if (field.getMovementCost(x, y) > 1) {
                symbol = '~';
            }
        }
    } else if (game.isFactoryAt(x, y)) {
        symbol = 'F';
    } else if (!field.isWalkable(x, y)) {
        symbol = '#';
    } else {
        auto robotId = field.getRobotAt(x, y);
        if (robotId.has_value()) {
            bool playerTeam = *robotId == game.getPlayerId() ||
                              game.getRobotById(*robotId).getTeam() == Team::PLAYER;
            symbol = playerTeam ? 'P' : 'E';
        } else if (field.getCellStatusCount(x, y) > 0) {
            symbol = '*';
        } else {
            symbol = field.getMovementCost(x, y) > 1 ? '~' : '.';
        }
    }

    std::string cell(1, symbol);
    if (mode == DisplayMode::ENEMIES && symbol == 'E') {
        return "\x1b[91m" + cell + "\x1b[0m";
    }
    if (mode == DisplayMode::WALLS && (symbol == '#' || symbol == 'F')) {
        return "\x1b[93m" + cell + "\x1b[0m";
    }
    if (mode == DisplayMode::STATUSES && visible && field.getCellStatusCount(x, y) > 0) {
        return "\x1b[96m" + cell + "\x1b[0m";
    }
    return cell;
}

std::string Renderer::makeBar(int current, int maximum) const {
    const int barWidth = 10;

    int filled = maximum > 0 ? static_cast<int>(static_cast<long long>(current) * barWidth / maximum) : 0;

    return "[" + std::string(filled, '#') + std::string(barWidth - filled, '-') + "]";
}

std::string Renderer::render(const Game &game) const {
    const GameField &field = game.getField();
    const Robot &player = game.getPlayer();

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

    // Нижняя граница поля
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
        result += " ATTACK BONUS: +" + std::to_string(player.getAttackBonus()) +
                  " (" + std::to_string(player.getAttackBoostTurnsLeft()) + " turns)\n";
    }
    if (player.hasInventory()) {
        result += " INVENTORY: " + std::to_string(player.getInventory().getItemCount()) + " items\n";
    }

    result += " MOVEMENT: " + std::to_string(game.getMovementPointsLeft()) + "/" + std::to_string(player.getSpeed()) +
              "\n";

    result += " ENEMIES LEFT: " + std::to_string(game.getEnemiesRemaining()) + "\n";
    result += " STATUSES:";
    if (player.getStatusCount() == 0) {
        result += " None";
    }
    for (std::size_t i = 0; i < player.getStatusCount(); ++i) {
        const Status& effect = player.getStatus(i);
        result += " " + std::string(effect.getName()) + " (" + std::to_string(effect.getValue()) + ")";
    }
    result += "\n * - Cell with statuses\n";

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
