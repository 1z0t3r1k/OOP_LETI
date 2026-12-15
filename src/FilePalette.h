#ifndef LB1_FILEPALETTE_H
#define LB1_FILEPALETTE_H

#include "CellStyle.h"

#include <array>
#include <cstddef>
#include <iosfwd>

class FilePalette {
private:
    static constexpr auto modeCount = static_cast<std::size_t>(DisplayMode::COUNT);
    static constexpr auto cellCount = static_cast<std::size_t>(CellView::COUNT);

    std::array<std::array<CellStyle, cellCount>, modeCount> styles{};

public:
    explicit FilePalette(std::istream& input);

    CellStyle getStyle(DisplayMode mode, CellView cell) const;
    const char* getModeName(DisplayMode mode) const;
};

#endif
