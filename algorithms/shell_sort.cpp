//
// Created by MattFor on 31.03.2025.
//

#include "sorting_algorithms.h"

bool shell_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t generation  = 0;
    static size_t        i           = 0;
    static size_t        j           = 0;
    static size_t        gap         = 0;
    static bool          inInnerLoop = false;

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        gap         = values.size() / 2;
        i           = gap;
        j           = gap;
        inInnerLoop = false;
    }

    if (values.size() < 2)
    {
        return true;
    }

    // Every gap has been worked through, the array is sorted
    if (gap == 0)
    {
        return true;
    }

    if (i < values.size())
    {
        if (!inInnerLoop)
        {
            j           = i;
            inInnerLoop = true;
        }

        // Continue shifting the element at position j back if necessary
        if (j >= gap)
        {
            const float leftVal = values[j - gap].getValue();
            arrayAccesses++; // Count access for values[j-gap]
            const float currentVal = values[j].getValue();
            arrayAccesses++; // Count access for values[j]

            comparisons++;
            if (leftVal > currentVal)
            {
                std::swap(values[j - gap], values[j]);
                arrayAccesses += 2; // Count two accesses for the swap
                playTone(values[j - gap].getValue(), duration_ms);
                j -= gap;

                return false; // Continue inner loop in the next step
            }
        }

        // Finished shifting element at i and moving to the next element
        i++;
        inInnerLoop = false;

        return false;
    }

    // Finished one pass, reducing the gap
    gap         /= 2;
    i           = gap;
    inInnerLoop = false;

    return gap == 0;
}
