#ifndef LB1_CELLSTYLE_H
#define LB1_CELLSTYLE_H

enum class DisplayMode { STANDARD, ENEMIES, WALLS, STATUSES, COUNT };
enum class CellView { UNKNOWN, EMPTY, PLAYER, ALLY, ENEMY, WALL, FACTORY, SLOW, STATUS, COUNT };

struct CellStyle {
    char symbol;
    int color;
};

#endif
