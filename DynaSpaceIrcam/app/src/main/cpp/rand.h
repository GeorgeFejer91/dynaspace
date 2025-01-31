#ifndef OSC_RAND_H
#define OSC_RAND_H

#include <vector>
#include <random>
#include <algorithm>

class RandGenerator {
public:
    // Constructor that generates all vectors upon instantiation
    RandGenerator();

    // Getters to access the generated vectors
    const std::vector<bool>& getBooleanVector() const;
    const std::vector<int>& getValuesInRange() const;
    const std::vector<int>& getEqualDistributionValues() const;

private:
    // Private member variables to store the generated vectors
    std::vector<bool> booleanVector;
    std::vector<int> valuesInRange;
    std::vector<int> equalDistributionValues;

    // Private helper functions to generate each vector
    void generateBooleanAndDistributionVectors();
    void generateRangeVector();
};

#endif // OSC_RAND_H
