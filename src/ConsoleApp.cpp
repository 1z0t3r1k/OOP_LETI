//
// Created by user on 11.10.2026.
//

#include "ConsoleApp.h"
#include "AreaAttack.h"
#include "Heal.h"
#include "RangedAttack.h"
#include "Teleport.h"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <conio.h>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include "GameConstants.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace {
    void enableConsoleColors() {
        HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode;
        if (GetConsoleMode(output, &mode)) {
            SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }

    std::vector<std::unique_ptr<Ability>> createAbilities() {
        std::vector<std::unique_ptr<Ability>> abilities;
        abilities.push_back(std::make_unique<AreaAttack>());
        abilities.push_back(std::make_unique<RangedAttack>());
        abilities.push_back(std::make_unique<Heal>());
        abilities.push_back(std::make_unique<Teleport>());
        return abilities;
    }

    int readChoice(int optionCount, int firstOption = 1) {
        std::string input;
        while (std::cout << "> " && std::getline(std::cin, input)) {
            std::istringstream choice(input);
            int number;
            char extra;
            if (choice >> number && !(choice >> extra) && number >= firstOption && number <= optionCount) {
                return number;
            }
            std::cout << "Enter a number from " << firstOption << " to " << optionCount << ".\n";
        }
        return 0;
    }

    std::unique_ptr<Ability> chooseStartingAbility() {
        auto abilities = createAbilities();
        std::cout << "\nChoose your starting ability:\n";
        for (std::size_t i = 0; i < abilities.size(); ++i) {
            std::cout << i + 1 << " - " << abilities[i]->getName()
                      << " (" << abilities[i]->getEnergyCost() << " energy)\n";
        }

        int choice = readChoice(static_cast<int>(abilities.size()));
        if (choice == 0) {
            return nullptr;
        }
        return std::move(abilities[choice - 1]);
    }

    bool useInventoryItem(Game& game) {
        const Inventory& inventory = game.getPlayer().getInventory();
        std::cout << "\nInventory:\n";
        if (inventory.getItemCount() == 0) {
            std::cout << "Your inventory is empty.\n";
        }
        for (std::size_t index = 0; index < inventory.getItemCount(); ++index) {
            std::cout << index + 1 << " - " << inventory.getItem(index).getName() << '\n';
        }
        std::cout << "0 - Back\n";
        int choice = readChoice(static_cast<int>(inventory.getItemCount()), 0);
        if (!std::cin) {
            return false;
        }
        if (choice != 0) {
            game.usePlayerItem(choice - 1);
        }
        return true;
    }

    bool chooseRankRewards(Game& game) {
        while (game.getPendingRankRewards() > 0 && game.getPlayer().isAlive()) {
            const Robot& player = game.getPlayer();
            std::vector<std::size_t> upgradeIndices;
            std::vector<std::unique_ptr<Ability>> newAbilities;

            for (std::size_t i = 0; i < player.getAbilityCount(); ++i) {
                if (player.getAbility(i).canUpgrade()) {
                    upgradeIndices.push_back(i);
                }
            }
            for (auto& ability : createAbilities()) {
                if (!player.hasAbility(ability->getType())) {
                    newAbilities.push_back(std::move(ability));
                }
            }

            std::cout << "\nRank reward! Current rank: " << player.getRank()
                      << ". Choices left: " << game.getPendingRankRewards() << "\n";
            int number = 1;
            for (std::size_t index : upgradeIndices) {
                std::cout << number++ << " - Improve " << player.getAbility(index).getName() << '\n';
            }
            for (const auto& ability : newAbilities) {
                std::cout << number++ << " - Learn " << ability->getName() << '\n';
            }

            int choice = readChoice(number - 1);
            if (choice == 0) {
                return false;
            }

            int upgradeCount = static_cast<int>(upgradeIndices.size());
            bool accepted;
            if (choice <= upgradeCount) {
                accepted = game.upgradePlayerAbility(upgradeIndices[choice - 1]);
            } else {
                accepted = game.learnPlayerAbility(std::move(newAbilities[choice - upgradeCount - 1]));
            }
            if (!accepted) {
                std::cout << "This choice is unavailable. Choose again.\n";
            }
        }
        return true;
    }

    int readFieldSize() {
        std::string input;
        if (!(std::cin >> input)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return GameConstants::MIN_FIELD_SIZE;
        }

        const char *begin = input.data();
        const char *end = begin + input.size();
        if (*begin == '+') {
            ++begin;
            if (begin == end || *begin < '0' || *begin > '9') {
                return GameConstants::MIN_FIELD_SIZE;
            }
        }

        long long value = 0;
        auto [next, error] = std::from_chars(begin, end, value);
        if (next != end || error == std::errc::invalid_argument) {
            return GameConstants::MIN_FIELD_SIZE;
        }
        if (error == std::errc::result_out_of_range) {
            return *begin == '-' ? GameConstants::MIN_FIELD_SIZE : GameConstants::MAX_FIELD_SIZE;
        }
        return static_cast<int>(std::clamp(value, static_cast<long long>(GameConstants::MIN_FIELD_SIZE),
                                           static_cast<long long>(GameConstants::MAX_FIELD_SIZE)));
    }
}

void ConsoleApp::run() {
    enableConsoleColors();
    std::cout << "Enter map width (" << GameConstants::MIN_FIELD_SIZE << "-" << GameConstants::MAX_FIELD_SIZE << "): ";
    int width = readFieldSize();

    std::cout << "Enter map height (" << GameConstants::MIN_FIELD_SIZE << "-" << GameConstants::MAX_FIELD_SIZE << "): ";
    int height = readFieldSize();
    std::cout << "Using map size: " << width << " x " << height << '\n';
    // Место для создания врагов и клеток

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    auto startingAbility = chooseStartingAbility();
    if (!startingAbility) {
        return;
    }
    Game game(width, height, std::move(startingAbility));

    Team teamEnemy = Team::ENEMY;
    Team teamFriend = Team::PLAYER;

    // Враги
    // game.addRobot(width - 2, height - 2, teamEnemy);
    // game.addRobot(width - 2, 1, teamEnemy);
    // game.addRobot(1, height - 2, teamEnemy);
    // game.addRobot(width - 1, 0, teamEnemy);
    // game.addRobot(0, height - 1, teamEnemy);
    // game.addRobot(width - 1, height - 1, teamEnemy);

    // Союзники
    game.addRobot(1, 3, teamEnemy);
    game.addRobot(5, 3, teamEnemy);
    game.addRobot(7, 3, teamEnemy);

    // Стены
    game.makeBarrier(2, 1);
    game.makeBarrier(2, 2);
    game.makeBarrier(2, 3);

    // Фабрика роботов
    game.addFactory(width - 2, height - 2, 3);
    game.generateCellStatuses();

    //

    bool isRunning = true;

    while (isRunning) {
        std::cout << "\x1b[2J\x1b[H";
        std::cout << renderer.render(game);
        std::cout << "\nWASD - Move | SPACE - End turn | I - Inventory | V - View | Q - Quit\n";
        const Robot& player = game.getPlayer();
        for (std::size_t i = 0; i < player.getAbilityCount() && i < 9; ++i) {
            const Ability& ability = player.getAbility(i);
            std::cout << i + 1 << " - Use " << ability.getName()
                      << " (" << ability.getEnergyCost() << " energy)\n";
        }
        std::cout << std::flush;

        char command = static_cast<char>(_getch());

        if (command == 'q') {
            return;
        }
        if (command == 'v') {
            renderer.nextMode();
            continue;
        }

        GameStatus gameStatus = GameStatus::IN_PROGRESS;

        if (command == ' ') {
            gameStatus = game.finishTurn();
        } else if (command == 'i') {
            if (!useInventoryItem(game)) {
                return;
            }
            gameStatus = game.getStatus();
        } else if (command >= '1' && command <= '9') {
            std::size_t index = command - '1';
            if (index >= player.getAbilityCount()) {
                continue;
            }
            auto [x, y] = game.getField().getRobotPosition(game.getPlayerId());
            if (player.getAbility(index).requiresTarget()) {
                std::cout << "Your position: (" << x << ", " << y
                          << "). Enter target x y (top-left is 0 0), or Enter to cancel: ";
                std::string input;
                if (!std::getline(std::cin, input)) {
                    return;
                }
                std::istringstream coordinates(input);
                char extra;
                if (!(coordinates >> x >> y) || coordinates >> extra) {
                    continue;
                }
            }
            game.usePlayerAbility(index, x, y);
            gameStatus = game.getStatus();
        } else {
            auto [x, y] = game.getField().getRobotPosition(game.getPlayerId());

            switch (command) {
                case 'w':
                    y--;
                    break;
                case 's':
                    y++;
                    break;
                case 'a':
                    x--;
                    break;
                case 'd':
                    x++;
                    break;
                default:
                    continue;
            }

            gameStatus = game.processPlayerMove(x, y);
        }

        if (!chooseRankRewards(game)) {
            return;
        }
        if (gameStatus == GameStatus::IN_PROGRESS && game.getMovementPointsLeft() == 0) {
            gameStatus = game.finishTurn();
            if (!chooseRankRewards(game)) {
                return;
            }
        }

        if (gameStatus != GameStatus::IN_PROGRESS) {
            std::cout << "\x1b[2J\x1b[H";
            std::cout << renderer.render(game);

            if (gameStatus == GameStatus::WON) {
                std::cout << "\nYOU WON!\n";
            } else {
                std::cout << "\nYOU LOST!\n";
            }

            std::cout << "\nPress any key to exit..." << std::flush;
            _getch();

            isRunning = false;
        }
    }
}
