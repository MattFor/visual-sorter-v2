//
// Created by MattFor on 31.03.2025.
//

#include "sorting_algorithms.h"

bool cocktail_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t generation = 0;
    static size_t        i          = 0;
    static size_t        end        = 0;
    static size_t        start      = 0;

    static bool forward = true;
    static bool swapped = false;

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        i       = 0;
        start   = 0;
        forward = true;
        swapped = false;
        end     = values.empty() ? 0 : values.size() - 1;
    }

    // Already sorted
    if (values.size() < 2)
    {
        return true;
    }

    // Keep the window inside the array should it have shrunk mid-sort
    end = std::min(end, values.size() - 1);

    // The unsorted window has closed, everything is in place
    if (start >= end)
    {
        return true;
    }

    // Forward pass: iterate from left to right, floating the largest element up
    if (forward)
    {
        // Read two adjacent elements and count the accesses
        const float left = values[i].getValue();
        arrayAccesses++; // Access for values[i]
        const float right = values[i + 1].getValue();
        arrayAccesses++; // Access for values[i+1]

        comparisons++;
        if (left > right)
        {
            std::swap(values[i], values[i + 1]);
            arrayAccesses += 2;

            playTone(values[i].getValue(), duration_ms);
            swapped = true;
        }

        i++;

        if (i >= end)
        {
            // A full pass without a single swap means the array is sorted
            if (!swapped)
            {
                return true;
            }

            // The element at "end" is now final, so shrink the window and turn around
            swapped = false;
            end--;
            forward = false;
            i       = end;
        }

        return false;
    }

    // Backward pass: iterate from right to left, sinking the smallest element down
    const float left = values[i - 1].getValue();
    arrayAccesses++; // Access for values[i-1]
    const float right = values[i].getValue();
    arrayAccesses++; // Access for values[i]

    comparisons++;
    if (left > right)
    {
        std::swap(values[i - 1], values[i]);
        arrayAccesses += 2;

        playTone(values[i].getValue(), duration_ms);
        swapped = true;
    }

    i--;

    if (i <= start)
    {
        if (!swapped)
        {
            return true;
        }

        // The element at "start" is now final, so shrink the window and turn around
        swapped = false;
        start++;
        forward = true;
        i       = start;
    }

    return false;
}
