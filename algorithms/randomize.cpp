//
// Created by MattFor on 31.03.2025.
//

#include <random>
#include <vector>

#include "sorting_algorithms.h"

bool randomize_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t generation = 0;
    static size_t        randomStep = 0; // Static counter to track the current step

    static std::random_device rd;        // Non-deterministic seed source
    static std::mt19937       gen(rd()); // Mersenne Twister engine seeded with rd()

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        randomStep = 0;
    }

    (void)comparisons; // Shuffling never compares anything

    // Check if all steps have been completed
    if (randomStep >= values.size())
    {
        randomStep = 0; // Reset for the next use
        return true;    // Indicate that randomisation is complete
    }

    std::uniform_int_distribution dis(randomStep, values.size() - 1);
    const size_t                  j = dis(gen);

    // Swap the current element with the randomly chosen element
    std::swap(values[randomStep], values[j]);
    arrayAccesses += 2;

    playTone(values[randomStep].getValue(), duration_ms);

    randomStep++;
    return false; // Randomisation is not yet complete
}
