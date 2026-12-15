#ifndef LB1_STANDARDPALETTE_H
#define LB1_STANDARDPALETTE_H

#include "CellStyle.h"

class StandardPalette {
public:
    CellStyle getStyle(DisplayMode mode, CellView cell) const;
    const char* getModeName(DisplayMode mode) const;
};

#endif
