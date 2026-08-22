//
// Created by MattFor on 31.03.2025.
//

#include <vector>
#include <utility>

#include "sorting_algorithms.h"

bool quicksort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t                                          generation   = 0;
    static std::ptrdiff_t                                         i            = 0, j = 0;
    static float                                                  pivot        = 0.0f;
    static std::ptrdiff_t                                         low          = 0, high = 0;
    static bool                                                   partitioning = false;
    static std::vector<std::pair<std::ptrdiff_t, std::ptrdiff_t>> stack;

    // Re-initialize whenever a new sort has been started. Leftover ranges from an
    // abandoned sort would index outside a smaller array and corrupt memory.
    if (sorting_state_stale(generation))
    {
        stack.clear();
        partitioning = false;

        if (values.size() > 1)
        {
            stack.emplace_back(0, static_cast<std::ptrdiff_t>(values.size()) - 1);
        }
    }

    if (values.size() < 2)
    {
        return true;
    }

    if (stack.empty() && !partitioning)
    {
        return true;
    }

    if (!partitioning)
    {
        // Pop the next subarray
        auto [l, r] = stack.back();
        stack.pop_back();
        low  = l;
        high = r;

        if (low >= high)
        {
            return false; // This segment is already sorted
        }

        // Use median-of-three pivot selection, which keeps already sorted and
        // reverse sorted input off quicksort's O(n^2) worst case
        const std::ptrdiff_t mid = low + ( high - low ) / 2;
        const float          a   = values[low].getValue();
        arrayAccesses++; // access for values[low]
        const float b = values[mid].getValue();
        arrayAccesses++; // access for values[mid]
        const float c = values[high].getValue();
        arrayAccesses++; // access for values[high]

        std::ptrdiff_t pivotIndex;
        comparisons += 2;
        if (( a <= b && b <= c ) || ( c <= b && b <= a ))
        {
            pivotIndex = mid;
        }
        else
        {
            comparisons += 2;
            pivotIndex  = ( b <= a && a <= c ) || ( c <= a && a <= b ) ? low : high;
        }

        // Move pivot to end
        std::swap(values[pivotIndex], values[high]);
        arrayAccesses += 2; // Count swap accesses
        // Retrieve pivot value
        pivot         = values[high].getValue();
        arrayAccesses++; // access for pivot

        i            = low;
        j            = low;
        partitioning = true;
    }

    // Partitioning: Process one element per call
    if (j < high)
    {
        const float currentVal = values[j].getValue();
        arrayAccesses++; // access for values[j]

        comparisons++; // for currentVal < pivot comparison
        if (currentVal < pivot)
        {
            std::swap(values[i], values[j]);
            arrayAccesses += 2; // Count swap accesses
            playTone(values[i].getValue(), duration_ms);
            i++;
        }

        j++;
        return false;
    }

    // Finalize partition: place pivot in its correct position
    std::swap(values[i], values[high]);
    arrayAccesses += 2; // Count swap accesses
    playTone(values[i].getValue(), duration_ms);
    partitioning = false;

    // Push left subarray
    if (low < i - 1)
    {
        stack.emplace_back(low, i - 1);
    }

    // Push right subarray
    if (i + 1 < high)
    {
        stack.emplace_back(i + 1, high);
    }

    return stack.empty();
}
