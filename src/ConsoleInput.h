#ifndef LB1_CONSOLEINPUT_H
#define LB1_CONSOLEINPUT_H

#include "Command.h"

#include <array>
#include <iosfwd>
#include <optional>
#include <string>
#include <utility>

class ConsoleInput {
private:
    struct Binding {
        const char* name;
        char key;
        Command command;
    };

    using Bindings = std::array<Binding, 19>;

    static const Bindings defaultBindings;
    Bindings bindings = defaultBindings;

    static char normalizeKey(char key);

public:
    bool loadBindings(std::istream& config);
    std::optional<Command> commandForKey(char key) const;
    std::string getKeyName(Command::Type type, std::size_t abilityIndex = 0) const;

    std::optional<Command> readCommand() const;
    std::optional<int> readChoice(int firstOption, int lastOption) const;
    std::optional<std::pair<int, int>> readTarget() const;
    bool isOpen() const;
};

#endif
