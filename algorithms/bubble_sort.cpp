//
// Created by MattFor on 31.03.2025.
//

#include "sorting_algorithms.h"

bool bubble_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    // Static variables to maintain state between calls
    static std::uint64_t generation = 0;
    static size_t        i          = 0;
    static size_t        n          = 0;
    static bool          swapped    = false;

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        i       = 0;
        n       = values.size();
        swapped = false;
    }

    // If there are fewer than two elements, it's already sorted
    if (values.size() < 2)
    {
        return true;
    }

    // Guard against the array shrinking underneath a sort that is already running
    n = std::min(n, values.size());

    // If only one element remains in the unsorted portion the sorting is complete
    if (n <= 1)
    {
        return true;
    }

    // Check if we've reached the end of the current pass
    if (i >= n - 1)
    {
        if (!swapped)
        {
            // No swaps in this pass mean the array is sorted
            return true;
        }

        // Prepare for the next pass
        n--;         // The last element is now in its final position
        i       = 0; // Reset index to start new pass
        swapped = false;

        return false;
    }

    // Count array accesses for the two elements being compared
    const float left = values[i].getValue();
    arrayAccesses++; // Access for values[i]
    const float right = values[i + 1].getValue();
    arrayAccesses++; // Access for values[i+1]

    // Count the comparison between the two elements
    comparisons++;
    if (left > right)
    {
        std::swap(values[i], values[i + 1]);
        arrayAccesses += 2;

        playTone(values[i].getValue(), duration_ms);
        swapped = true;
    }

    i++;
    return false; // Sorting is still in progress
}
