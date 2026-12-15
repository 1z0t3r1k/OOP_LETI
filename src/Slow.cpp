#include "Slow.h"

#include <stdexcept>

Slow::Slow(int duration)
    : turnsLeft(duration) {
    if (duration <= 0) {
        throw std::invalid_argument("Slow duration must be positive");
    }
}

std::unique_ptr<Status> Slow::clone() const {
    return std::make_unique<Slow>(*this);
}

void Slow::merge(const Status& other) {
    turnsLeft += other.getValue();
}

int Slow::onTurnEnd() {
    if (turnsLeft > 0) {
        --turnsLeft;
    }
    return 0;
}
