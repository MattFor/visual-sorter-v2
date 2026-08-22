//
// Created by MattFor on 31.03.2025.
//

#include "sorting_algorithms.h"

bool gnome_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t generation = 0;
    static size_t        index      = 1;

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        index = 1;
    }

    if (values.size() < 2)
    {
        return true;
    }

    // Keep the walker inside the array should it have shrunk mid-sort
    index = std::clamp<size_t>(index, 1, values.size());

    // Walked off the end: every pair is in order
    if (index >= values.size())
    {
        return true;
    }

    // Retrieve the two adjacent elements and count each access
    const float left = values[index - 1].getValue();
    arrayAccesses++; // Access for values[index - 1]
    const float right = values[index].getValue();
    arrayAccesses++; // Access for values[index]

    comparisons++;
    if (left <= right)
    {
        index++;
    }
    else
    {
        std::swap(values[index - 1], values[index]);
        arrayAccesses += 2;

        playTone(values[index - 1].getValue(), duration_ms);

        // Step back, but never past the first pair
        if (index > 1)
        {
            index--;
        }
    }

    return index >= values.size();
}
