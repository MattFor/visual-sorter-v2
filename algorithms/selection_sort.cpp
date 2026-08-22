//
// Created by MattFor on 31.03.2025.
//

#include "sorting_algorithms.h"

bool selection_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t generation = 0;
    static size_t        i          = 0;
    static size_t        j          = 1;
    static size_t        minIndex   = 0;

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        i        = 0;
        j        = 1;
        minIndex = 0;
    }

    if (values.size() < 2)
    {
        return true;
    }

    // When we reach the last element, the sort is done
    if (i >= values.size() - 1)
    {
        return true;
    }

    // Traverse the unsorted portion, searching for the minimum element
    if (j < values.size())
    {
        // Retrieve values for comparison and count accesses
        const float currentVal = values[j].getValue();
        arrayAccesses++; // Access for values[j]
        const float minVal = values[minIndex].getValue();
        arrayAccesses++; // Access for values[minIndex]

        comparisons++;
        if (currentVal < minVal)
        {
            minIndex = j;
        }

        j++;
        return false;
    }

    // End of inner loop: swap the smallest element with element at index i
    if (minIndex != i)
    {
        std::swap(values[i], values[minIndex]);
        arrayAccesses += 2;
        playTone(values[i].getValue(), duration_ms);
    }

    i++;
    j        = i + 1;
    minIndex = i;

    return false;
}
