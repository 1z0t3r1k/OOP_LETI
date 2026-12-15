#include "Burning.h"
#include "GameConstants.h"

#include <stdexcept>

Burning::Burning(int duration, std::optional<std::size_t> damageSource)
    : turnsLeft(duration),
      damageSource(damageSource) {
    if (duration <= 0) {
        throw std::invalid_argument("Burning duration must be positive");
    }
}

std::unique_ptr<Status> Burning::clone() const {
    return std::make_unique<Burning>(*this);
}

void Burning::merge(const Status& other) {
    turnsLeft += other.getValue();
    damageSource = other.getDamageSource();
}

int Burning::onTurnEnd() {
    if (turnsLeft == 0) {
        return 0;
    }
    --turnsLeft;
    return GameConstants::BURNING_DAMAGE;
}
