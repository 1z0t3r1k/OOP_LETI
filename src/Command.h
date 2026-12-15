#ifndef LB1_COMMAND_H
#define LB1_COMMAND_H

#include <cstddef>

struct Command {
    enum class Type {
        MOVE_UP,
        MOVE_DOWN,
        MOVE_LEFT,
        MOVE_RIGHT,
        END_TURN,
        INVENTORY,
        CHANGE_VIEW,
        MAIN_MENU,
        SAVE,
        LOAD,
        USE_ABILITY
    };

    Type type;
    std::size_t abilityIndex = 0;
};

#endif
