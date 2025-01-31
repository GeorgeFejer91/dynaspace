#include "chrono.h"

Chrono::Chrono() : startTime(std::chrono::steady_clock::now()) {}

void Chrono::start() {
    startTime = std::chrono::steady_clock::now();
}

bool Chrono::hasTimePassed(long milliseconds) const {
    return getTimer() >= milliseconds;
}

int Chrono::getTimer() const {
    auto currentTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime);
    return static_cast<int>(duration.count());
}
