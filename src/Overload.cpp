#include "Overload.h"

std::unique_ptr<Status> Overload::clone() const {
    return std::make_unique<Overload>(*this);
}

void Overload::merge(const Status&) {
    active = true;
}

bool Overload::onAbilityAttempt() {
    if (!active) {
        return true;
    }
    active = false;
    return false;
}
