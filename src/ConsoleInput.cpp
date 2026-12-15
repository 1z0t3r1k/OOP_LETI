#include "ConsoleInput.h"

#include <algorithm>
#include <cctype>
#include <conio.h>
#include <cstdio>
#include <iostream>
#include <sstream>

const ConsoleInput::Bindings ConsoleInput::defaultBindings{{{"move_up", 'w', {Command::Type::MOVE_UP}},
                                                            {"move_down", 's', {Command::Type::MOVE_DOWN}},
                                                            {"move_left", 'a', {Command::Type::MOVE_LEFT}},
                                                            {"move_right", 'd', {Command::Type::MOVE_RIGHT}},
                                                            {"end_turn", ' ', {Command::Type::END_TURN}},
                                                            {"inventory", 'i', {Command::Type::INVENTORY}},
                                                            {"change_view", 'v', {Command::Type::CHANGE_VIEW}},
                                                            {"main_menu", 'q', {Command::Type::MAIN_MENU}},
                                                            {"save", 'f', {Command::Type::SAVE}},
                                                            {"load", 'l', {Command::Type::LOAD}},
                                                            {"ability_1", '1', {Command::Type::USE_ABILITY, 0}},
                                                            {"ability_2", '2', {Command::Type::USE_ABILITY, 1}},
                                                            {"ability_3", '3', {Command::Type::USE_ABILITY, 2}},
                                                            {"ability_4", '4', {Command::Type::USE_ABILITY, 3}},
                                                            {"ability_5", '5', {Command::Type::USE_ABILITY, 4}},
                                                            {"ability_6", '6', {Command::Type::USE_ABILITY, 5}},
                                                            {"ability_7", '7', {Command::Type::USE_ABILITY, 6}},
                                                            {"ability_8", '8', {Command::Type::USE_ABILITY, 7}},
                                                            {"ability_9", '9', {Command::Type::USE_ABILITY, 8}}}};

char ConsoleInput::normalizeKey(char key) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
}

bool ConsoleInput::loadBindings(std::istream& config) {
    bindings = defaultBindings;
    auto newBindings = defaultBindings;
    for (auto& binding : newBindings) {
        binding.key = '\0';
    }

    std::string line;
    while (std::getline(config, line)) {
        std::istringstream row(line);
        std::string name;
        if (!(row >> name)) {
            continue;
        }

        std::string keyName;
        std::string extra;
        if (!(row >> keyName) || row >> extra) {
            return false;
        }

        char key;
        if (keyName == "SPACE") {
            key = ' ';
        } else if (keyName.size() == 1 && keyName[0] >= '!' && keyName[0] <= '~') {
            key = normalizeKey(keyName[0]);
        } else {
            return false;
        }

        auto binding = std::find_if(newBindings.begin(), newBindings.end(),
                                    [&](const Binding& entry) { return name == entry.name; });
        if (binding == newBindings.end() || binding->key != '\0' ||
            std::any_of(newBindings.begin(), newBindings.end(),
                        [&](const Binding& entry) { return entry.key == key; })) {
            return false;
        }
        binding->key = key;
    }

    if (!config.eof() || config.bad() ||
        std::any_of(newBindings.begin(), newBindings.end(),
                    [](const Binding& binding) { return binding.key == '\0'; })) {
        return false;
    }

    bindings = newBindings;
    return true;
}

std::optional<Command> ConsoleInput::commandForKey(char key) const {
    key = normalizeKey(key);
    for (const auto& binding : bindings) {
        if (binding.key == key) {
            return binding.command;
        }
    }
    return std::nullopt;
}

std::string ConsoleInput::getKeyName(Command::Type type, std::size_t abilityIndex) const {
    for (const auto& binding : bindings) {
        if (binding.command.type == type && binding.command.abilityIndex == abilityIndex) {
            if (binding.key == ' ') {
                return "SPACE";
            }
            return std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(binding.key))));
        }
    }
    return {};
}

std::optional<Command> ConsoleInput::readCommand() const {
    while (true) {
        int key = _getch();
        if (key == EOF) {
            return std::nullopt;
        }
        if (key == 0 || key == 224) {
            _getch();
            continue;
        }
        if (auto command = commandForKey(static_cast<char>(key))) {
            return command;
        }
    }
}

std::optional<int> ConsoleInput::readChoice(int firstOption, int lastOption) const {
    std::string line;
    if (std::getline(std::cin, line)) {
        std::istringstream choice(line);
        int number;
        char extra;
        if (choice >> number && !(choice >> extra) && number >= firstOption && number <= lastOption) {
            return number;
        }
    }
    return std::nullopt;
}

std::optional<std::pair<int, int>> ConsoleInput::readTarget() const {
    std::string line;
    if (std::getline(std::cin, line)) {
        std::istringstream coordinates(line);
        int x;
        int y;
        char extra;
        if (coordinates >> x >> y && !(coordinates >> extra)) {
            return std::pair{x, y};
        }
    }
    return std::nullopt;
}

bool ConsoleInput::isOpen() const {
    return static_cast<bool>(std::cin);
}
