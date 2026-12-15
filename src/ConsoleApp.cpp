//
// Created by user on 11.10.2026.
//

#include "ConsoleApp.h"
#include "AreaAttack.h"
#include "Campaign.h"
#include "FixedLevels.h"
#include "GameConstants.h"
#include "RandomLevels.h"
#include "Heal.h"
#include "RangedAttack.h"
#include "Teleport.h"
#include <fstream>
#include <iostream>
#include <string>
#include <stdexcept>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

void ConsoleApp::enableConsoleColors() {
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(output, &mode)) {
        SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}

std::vector<std::unique_ptr<Ability>> ConsoleApp::createAbilities() {
    std::vector<std::unique_ptr<Ability>> abilities;
    abilities.push_back(std::make_unique<AreaAttack>());
    abilities.push_back(std::make_unique<RangedAttack>());
    abilities.push_back(std::make_unique<Heal>());
    abilities.push_back(std::make_unique<Teleport>());
    return abilities;
}

int ConsoleApp::readChoice(int optionCount, int firstOption) {
    while (true) {
        std::cout << "> ";
        if (auto choice = input.readChoice(firstOption, optionCount)) {
            return *choice;
        }
        if (!input.isOpen()) {
            return 0;
        }
        std::cout << "Enter a number from " << firstOption << " to " << optionCount << ".\n";
    }
}

std::unique_ptr<Ability> ConsoleApp::chooseStartingAbility() {
    auto abilities = createAbilities();
    std::cout << "\nChoose your starting ability:\n";
    for (std::size_t i = 0; i < abilities.size(); ++i) {
        std::cout << i + 1 << " - " << abilities[i]->getName() << " (" << abilities[i]->getEnergyCost() << " energy)\n";
    }

    std::cout << "0 - Main menu\n";
    int choice = readChoice(static_cast<int>(abilities.size()), 0);
    if (choice == 0) {
        return nullptr;
    }
    return std::move(abilities[choice - 1]);
}

bool ConsoleApp::useInventoryItem(Game& game) {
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
    if (!input.isOpen()) {
        return false;
    }
    if (choice != 0) {
        game.usePlayerItem(choice - 1);
    }
    return true;
}

bool ConsoleApp::chooseRankRewards(Game& game) {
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

        std::cout << "0 - Main menu\n";
        int choice = readChoice(number - 1, 0);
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

ConsoleApp::ConsoleApp(const std::filesystem::path& levelsPath)
    : levelsPath(levelsPath),
      gameSave(levelsPath.parent_path() / "robot-arena.save") {
}

bool ConsoleApp::loadGame(std::string& notice) {
    try {
        SavedGame candidate = gameSave.load();
        std::pair<int, int> levelSize;
        if (candidate.mode == GameMode::FIXED) {
            FixedLevels levels(levelsPath);
            if (!levels.hasLevel(candidate.level)) {
                throw std::runtime_error("The saved level is missing in levels.txt.");
            }
            levelSize = levels.getLevelSize(candidate.level);
        } else {
            levelSize = RandomLevels<0>(candidate.seed).getLevelSize(candidate.level);
        }

        const GameField& field = candidate.game.getField();
        if (levelSize != std::pair{field.getWidth(), field.getHeight()}) {
            throw std::runtime_error("The saved level has different dimensions.");
        }

        loadedGame.emplace(std::move(candidate));
        return true;
    } catch (const std::exception& error) {
        notice = std::string("Load failed: ") + error.what();
        return false;
    }
}

template <class LevelGenerator>
void ConsoleApp::runCampaign(LevelGenerator levelGenerator, std::unique_ptr<Ability> startingAbility, GameMode mode,
                             unsigned seed, SavedGame* saved) {
    Campaign<LevelGenerator> campaign(std::move(levelGenerator));
    auto play = [this, mode, seed](Game& game, int level) { return playLevel(game, level, mode, seed); };
    CampaignResult result =
        saved ? campaign.resume(saved->game, saved->level, play) : campaign.run(std::move(startingAbility), play);

    if (result == CampaignResult::WON) {
        std::cout << "\nYOU WON! All levels cleared.\n";
    } else if (result == CampaignResult::LOST) {
        std::cout << "\nYOU LOST!\n";
    }
}

void ConsoleApp::startCampaign(GameMode mode, std::unique_ptr<Ability> startingAbility, SavedGame* saved) {
    unsigned seed = saved ? saved->seed : std::random_device{}();
    switch (mode) {
        case GameMode::FIXED:
            runCampaign(FixedLevels(levelsPath), std::move(startingAbility), mode, seed, saved);
            break;
        case GameMode::RANDOM:
            runCampaign(RandomLevels<GameConstants::RANDOM_LEVEL_COUNT>(seed), std::move(startingAbility), mode, seed,
                        saved);
            break;
        case GameMode::ENDLESS:
            runCampaign(RandomLevels<0>(seed), std::move(startingAbility), mode, seed, saved);
            break;
    }
}

void ConsoleApp::run() {
    enableConsoleColors();
    std::ifstream controls(levelsPath.parent_path() / "controls.txt");
    if (!input.loadBindings(controls)) {
        std::cout << "Missing or invalid controls.txt. Using default controls.\n";
    }

    while (true) {
        try {
            if (loadedGame) {
                SavedGame saved = std::move(*loadedGame);
                loadedGame.reset();
                startCampaign(saved.mode, nullptr, &saved);
                continue;
            }

            std::cout << "\nRobot Arena\n"
                      << "1 - New game: Fixed levels\n"
                      << "2 - New game: Random levels\n"
                      << "3 - New game: Endless\n"
                      << "4 - Load game\n"
                      << "5 - Switch display style ("
                      << (std::holds_alternative<Renderer<>>(renderer) ? "standard" : "from file") << ")\n"
                      << "0 - Exit\n";
            int choice = readChoice(5, 0);
            if (choice == 0) {
                return;
            }
            if (choice == 4) {
                std::string notice;
                if (!loadGame(notice)) {
                    std::cout << notice << '\n';
                }
                continue;
            }

            if (choice == 5) {
                switchPalette();
                continue;
            }

            auto startingAbility = chooseStartingAbility();
            if (!input.isOpen()) {
                return;
            }
            if (startingAbility) {
                startCampaign(static_cast<GameMode>(choice), std::move(startingAbility));
            }
        } catch (const std::runtime_error& error) {
            std::cout << "\n" << error.what() << '\n';
        }
    }
}

void ConsoleApp::switchPalette() {
    if (std::holds_alternative<Renderer<FilePalette>>(renderer)) {
        renderer.emplace<Renderer<>>();
        return;
    }

    std::ifstream config(levelsPath.parent_path() / "display.txt");
    if (!config) {
        throw std::runtime_error("Cannot open display.txt.");
    }
    FilePalette palette(config);
    renderer.emplace<Renderer<FilePalette>>(std::move(palette));
}

std::string ConsoleApp::render(const Game& game) const {
    return std::visit([&game](const auto& view) { return view.render(game); }, renderer);
}

void ConsoleApp::showControls(const Robot& player) const {
    using Type = Command::Type;

    std::cout << "\n"
              << input.getKeyName(Type::MOVE_UP) << '/' << input.getKeyName(Type::MOVE_LEFT) << '/'
              << input.getKeyName(Type::MOVE_DOWN) << '/' << input.getKeyName(Type::MOVE_RIGHT)
              << " - Move (up/left/down/right) | " << input.getKeyName(Type::END_TURN) << " - End turn | "
              << input.getKeyName(Type::INVENTORY) << " - Inventory | " << input.getKeyName(Type::CHANGE_VIEW)
              << " - View | " << input.getKeyName(Type::MAIN_MENU) << " - Main menu | " << input.getKeyName(Type::SAVE)
              << " - Save | " << input.getKeyName(Type::LOAD) << " - Load\n";
    for (std::size_t i = 0; i < player.getAbilityCount() && i < 9; ++i) {
        const Ability& ability = player.getAbility(i);
        std::cout << input.getKeyName(Type::USE_ABILITY, i) << " - Use " << ability.getName() << " ("
                  << ability.getEnergyCost() << " energy)\n";
    }
}

void ConsoleApp::movePlayer(Game& game, int dx, int dy) {
    auto [x, y] = game.getField().getRobotPosition(game.getPlayerId());
    game.processPlayerMove(x + dx, y + dy);
}

bool ConsoleApp::useAbility(Game& game, std::size_t index) {
    const Robot& player = game.getPlayer();
    if (index >= player.getAbilityCount()) {
        return true;
    }

    auto [x, y] = game.getField().getRobotPosition(game.getPlayerId());
    if (player.getAbility(index).requiresTarget()) {
        std::cout << "Your position: (" << x << ", " << y
                  << "). Enter target x y (top-left is 0 0), or Enter to cancel: ";
        auto target = input.readTarget();
        if (!target) {
            return input.isOpen();
        }
        x = target->first;
        y = target->second;
    }

    game.usePlayerAbility(index, x, y);
    return true;
}

bool ConsoleApp::playLevel(Game& game, int level, GameMode mode, unsigned seed) {
    using Type = Command::Type;
    std::string notice;
    if (!chooseRankRewards(game)) {
        return false;
    }
    while (game.getStatus() == GameStatus::IN_PROGRESS) {
        std::cout << "\x1b[2J\x1b[HLevel " << level << '\n';
        std::cout << render(game);
        showControls(game.getPlayer());
        if (!notice.empty()) {
            std::cout << notice << '\n';
            notice.clear();
        }
        std::cout << std::flush;

        auto command = input.readCommand();
        if (!command) {
            return false;
        }

        switch (command->type) {
            case Type::MOVE_UP:
                movePlayer(game, 0, -1);
                break;
            case Type::MOVE_DOWN:
                movePlayer(game, 0, 1);
                break;
            case Type::MOVE_LEFT:
                movePlayer(game, -1, 0);
                break;
            case Type::MOVE_RIGHT:
                movePlayer(game, 1, 0);
                break;
            case Type::END_TURN:
                game.finishTurn();
                break;
            case Type::INVENTORY:
                if (!useInventoryItem(game)) {
                    return false;
                }
                break;
            case Type::CHANGE_VIEW:
                std::visit([](auto& view) { view.nextMode(); }, renderer);
                continue;
            case Type::MAIN_MENU:
                return false;
            case Type::SAVE:
                try {
                    gameSave.save(game, mode, level, seed);
                    notice = "Game saved.";
                } catch (const std::exception& error) {
                    notice = std::string("Save failed: ") + error.what();
                }
                continue;
            case Type::LOAD:
                if (loadGame(notice)) {
                    return false;
                }
                continue;
            case Type::USE_ABILITY:
                if (!useAbility(game, command->abilityIndex)) {
                    return false;
                }
                break;
        }

        if (!chooseRankRewards(game)) {
            return false;
        }
        if (game.getStatus() == GameStatus::IN_PROGRESS && game.getMovementPointsLeft() == 0) {
            game.finishTurn();
            if (!chooseRankRewards(game)) {
                return false;
            }
        }
    }

    std::cout << "\x1b[2J\x1b[HLevel " << level << '\n' << render(game);
    if (game.getStatus() == GameStatus::WON) {
        std::cout << "\nLevel cleared!\n";
    }
    return true;
}
