//
// Created by MattFor on 31.03.2025.
//

#include <random>
#include <algorithm>

#include "sorting_algorithms.h"

namespace
{
    bool is_sorted_with_counters(const std::vector<Value>& values, int& comparisons, int& arrayAccesses)
    {
        if (values.size() < 2)
        {
            return true;
        }

        for (size_t i = 0; i + 1 < values.size(); i++)
        {
            comparisons++;
            arrayAccesses += 2;

            if (values[i].getValue() > values[i + 1].getValue())
            {
                return false;
            }
        }

        return true;
    }
}

// Randomly shuffle until we get a sorted array
bool bogo_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::mt19937 rng(std::random_device{}());

    if (is_sorted_with_counters(values, comparisons, arrayAccesses))
    {
        return true;
    }

    std::ranges::shuffle(values, rng);
    arrayAccesses += 2 * static_cast<int>(values.size());

    playTone(values.front().getValue(), duration_ms);

    return false;
}
