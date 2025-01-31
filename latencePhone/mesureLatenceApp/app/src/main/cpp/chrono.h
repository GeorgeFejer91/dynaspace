#ifndef CHRONO_H
#define CHRONO_H

#include <chrono>

class Chrono {
public:
    Chrono();
    void start();
    bool hasTimePassed(long milliseconds) const;
    int getTimer() const; // Method to get the elapsed time in milliseconds

private:
    std::chrono::time_point<std::chrono::steady_clock> startTime;
};

#endif // CHRONO_H
