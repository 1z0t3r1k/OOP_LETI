#include "AreaAttack.h"

#include "AbilityContext.h"
#include "GameConstants.h"

#include <cstdlib>

AreaAttack::AreaAttack()
    : range(GameConstants::AREA_ATTACK_RANGE) {
}

const char* AreaAttack::getName() const {
    return "Area Attack";
}

int AreaAttack::getEnergyCost() const {
    return GameConstants::AREA_ATTACK_ENERGY_COST;
}

bool AreaAttack::apply(AbilityContext& context, int, int) {
    auto [x, y] = context.getCasterPosition();
    bool hit = false;

    for (int dy = -range; dy <= range; ++dy) {
        for (int dx = -range; dx <= range; ++dx) {
            int distance = std::abs(dx) + std::abs(dy);
            if (distance == 0 || distance > range) {
                continue;
            }
            if (context.dealDamage(x + dx, y + dy, GameConstants::AREA_ATTACK_DAMAGE)) {
                hit = true;
            }
        }
    }

    return hit;
}

void AreaAttack::upgrade() {
    range += GameConstants::AREA_ATTACK_UPGRADE_RANGE;
}
