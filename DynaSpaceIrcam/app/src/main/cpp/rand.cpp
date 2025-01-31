#include "rand.h"
#define TOTAL_VALUES 72
#define EXTRA_VALUES 5 // 5 extra n-uplets
#define FINAL_VALUES (TOTAL_VALUES + EXTRA_VALUES) // Total size becomes 77

// Constructor
RandGenerator::RandGenerator() {
    generateBooleanAndDistributionVectors(); // Generate both boolean and distribution vectors
    generateRangeVector(); // Generate the range vector separately
}

// Getter for boolean vector
const std::vector<bool>& RandGenerator::getBooleanVector() const {
    return booleanVector;
}

// Getter for values in range vector
const std::vector<int>& RandGenerator::getValuesInRange() const {
    return valuesInRange;
}

// Getter for equal distribution values vector
const std::vector<int>& RandGenerator::getEqualDistributionValues() const {
    return equalDistributionValues;
}

// Generates the boolean and equal distribution vectors together
void RandGenerator::generateBooleanAndDistributionVectors() {
    const int distinctValues = 6;

    std::random_device rd;
    std::mt19937 gen(rd());

    // Step 1: Create true/false and distribution pairs for values 0 to 5 repeated 4 times each
    std::vector<std::pair<bool, int>> n_tuples;
    for (int i = 0; i < 4; ++i) {
        for (int val = 0; val < distinctValues; ++val) {
            n_tuples.emplace_back(true, val);
            n_tuples.emplace_back(false, val);
        }
    }

    // Step 2: Add the extra 6 true and 6 false with value 6
    for (int i = 0; i < 12; ++i) {
        n_tuples.emplace_back(true, 6);
        n_tuples.emplace_back(false, 6);
    }

    // Step 3: Shuffle the main data
    std::shuffle(n_tuples.begin(), n_tuples.end(), gen);

    // Step 4: Generate 5 random n-uplets (boolean, distribution) and prepend them
    std::uniform_int_distribution<> disBool(0, 1);  // Random true/false
    std::uniform_int_distribution<> disValue(0, 6); // Random value between 0 and 6
    for (int i = 0; i < EXTRA_VALUES; ++i) {
        n_tuples.insert(n_tuples.begin(), std::make_pair(disBool(gen), disValue(gen)));
    }

    // Step 5: Separate the n-tuple into booleanVector and equalDistributionValues
    booleanVector.clear();
    equalDistributionValues.clear();
    for (const auto& nt : n_tuples) {
        booleanVector.push_back(nt.first);
        equalDistributionValues.push_back(nt.second);
    }
}


// Generates the values in range vector
void RandGenerator::generateRangeVector() {
    const int minValue = 700;
    const int maxValue = 1100;

    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_int_distribution<> disRange(minValue, maxValue);
    valuesInRange.reserve(FINAL_VALUES); // Adjust size to match the total number of values

    for (int i = 0; i < FINAL_VALUES; ++i) {
        valuesInRange.push_back(disRange(gen));
    }
}
