//
// Created by user on 04.11.2026.
//

#ifndef LB1_VISIBILITYSYSTEM_H
#define LB1_VISIBILITYSYSTEM_H

#include <vector>
#include <utility>

class VisibilitySystem {
private:
    friend class GameSave;

    int width;
    int height;

    std::vector<std::vector<bool>> visible;
    std::vector<std::vector<bool>> discovered;

public:
    VisibilitySystem(int width, int height);

    void update(const std::pair<int, int>& playerPosition, int range);

    bool isVisible(int x, int y) const;
    bool isDiscovered(int x, int y) const;
};

#endif
