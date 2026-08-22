//
// Created by MattFor on 31.03.2025.
//

#include <cstddef>

#include "sorting_algorithms.h"

bool heap_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    // Static state for incremental sorting
    static std::uint64_t  generation   = 0;
    static bool           buildingHeap = true;
    static std::ptrdiff_t heapSize     = 0;
    static std::ptrdiff_t i            = 0; // Last non-leaf index while building

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        buildingHeap = true;
        heapSize     = static_cast<std::ptrdiff_t>(values.size());
        i            = heapSize / 2 - 1;
    }

    if (values.size() < 2)
    {
        return true;
    }

    // Keep the heap inside the array should it have shrunk mid-sort
    heapSize = std::min(heapSize, static_cast<std::ptrdiff_t>(values.size()));

    // Sift down the element at index j until the subtree is a valid heap
    auto heapify_full = [&](const std::ptrdiff_t n, std::ptrdiff_t j)
    {
        while (true)
        {
            std::ptrdiff_t       largest = j;
            const std::ptrdiff_t left    = 2 * j + 1;
            const std::ptrdiff_t right   = 2 * j + 2;

            // Check left child
            if (left < n)
            {
                const float leftVal = values[left].getValue();
                arrayAccesses++; // Count access for left child
                const float largestVal = values[largest].getValue();
                arrayAccesses++; // Count access for current largest

                comparisons++;
                if (leftVal > largestVal)
                {
                    largest = left;
                }
            }

            // Check right child
            if (right < n)
            {
                const float rightVal = values[right].getValue();
                arrayAccesses++; // Count access for right child
                const float largestVal = values[largest].getValue();
                arrayAccesses++; // Count access for current largest

                comparisons++;
                if (rightVal > largestVal)
                {
                    largest = right;
                }
            }

            if (largest == j)
            {
                break; // Heap property satisfied
            }

            std::swap(values[j], values[largest]);
            arrayAccesses += 2; // Increment for the two element accesses in the swap

            playTone(values[j].getValue(), duration_ms);

            j = largest; // Continue sifting down the element
        }
    };

    // Building phase: Build the heap
    if (buildingHeap)
    {
        if (i >= 0)
        {
            heapify_full(heapSize, i); // Fully heapify the subtree at index i
            i--;

            return false;
        }

        // Finished building the heap
        buildingHeap = false;
        return false;
    }

    // Extraction phase: Remove the max element (at index 0) and reheapify
    if (heapSize > 1)
    {
        std::swap(values[0], values[heapSize - 1]);
        arrayAccesses += 2; // Increment for swap accesses
        playTone(values[heapSize - 1].getValue(), duration_ms);
        heapSize--;

        // Fully reheapify the new root
        heapify_full(heapSize, 0);

        return false;
    }

    return true;
}
