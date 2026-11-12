//
// Created by user on 11.10.2026.
//


#include "Renderer.h"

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
    result += " TURN: " + std::to_string(game.getTurn()) + "\n\n";

    result += "+";
    result.append(field.getWidth(), '-');
    result += "+\n";

    for (int y = 0; y < field.getHeight(); y++) {
        result += "|";

        for (int x = 0; x < field.getWidth(); x++) {
            if (!game.isVisible(x, y)) {
                if (game.isDiscovered(x, y) && game.isFactoryAt(x, y)) {
                    result += 'F';
                } else if (game.isDiscovered(x, y) && !field.isWalkable(x, y)) {
                    result += '#';
                } else if (game.isDiscovered(x, y) && field.getMovementCost(x, y) > 1) {
                    result += '~';
                } else {
                    result += '?';
                }

                continue;
            }

            if (game.isFactoryAt(x, y)) {
                result += 'F';
                continue;
            }
            if (!field.isWalkable(x, y)) {
                result += '#';
                continue;
            }

            auto robotId = field.getRobotAt(x, y);

            if (!robotId.has_value()) {
                if (field.getCellStatusCount(x, y) > 0) {
                    result += '*';
                } else {
                    result += field.getMovementCost(x, y) > 1 ? '~' : '.';
                }
            } else if (robotId.value() == game.getPlayerId() ||
                       game.getRobotById(robotId.value()).getTeam() == Team::PLAYER) {
                result += 'P';
            } else {
                result += 'E';
            }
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
