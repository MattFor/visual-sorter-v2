//
// Created by MattFor on 31.03.2025.
//

#include "sorting_algorithms.h"

bool insertion_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    // Static state variables to persist between calls
    static std::uint64_t generation = 0;
    static size_t        i          = 1; // current index in outer loop
    static size_t        j          = 1; // current index in inner loop

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        i = 1;
        j = 1;
    }

    // If there are fewer than two elements, nothing to sort
    if (values.size() < 2)
    {
        return true;
    }

    // If the outer loop has finished, sorting is complete
    if (i >= values.size())
    {
        return true;
    }

    // If we are in the middle of inserting element i
    if (j > 0)
    {
        // Read the two adjacent elements and count the accesses
        const float currentVal = values[j].getValue();
        arrayAccesses++; // Count access for values[j]
        const float prevVal = values[j - 1].getValue();
        arrayAccesses++; // Count access for values[j - 1]

        comparisons++;
        if (currentVal < prevVal)
        {
            std::swap(values[j - 1], values[j]);
            arrayAccesses += 2; // Count the two accesses in the swap
            playTone(values[j - 1].getValue(), duration_ms);
            j--; // Continue shifting the element left

            return false;
        }
    }

    // No more shifting needed for element i, move to the next element
    i++;
    j = i; // Reset inner loop pointer for new element

    return false;
}
