//
// Created by MattFor on 31.03.2025.
//

#include <vector>

#include "sorting_algorithms.h"

/**
 * Least-significant-digit radix sort with a counting-sort pass per digit.
 * Keys are the integer part of each value, shifted so the smallest one becomes
 * zero - that is what lets the algorithm handle negative values at all.
 */
bool radix_lsd_bucket_sort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    static std::uint64_t generation = 0;
    static long long     exp        = 1; // 1, 10, 100...
    static long long     maxKey     = 0; // Maximum key after shifting
    static long long     offset     = 0; // Offset to shift keys if negatives exist

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        // Compute the minimum and maximum values among all elements
        long long minVal = 0;
        long long maxVal = 0;
        bool      first  = true;

        for (const auto& v : values)
        {
            const auto x = static_cast<long long>(v.getValue());
            arrayAccesses++;

            if (first)
            {
                minVal = x;
                maxVal = x;
                first  = false;
                continue;
            }

            comparisons++;
            if (x < minVal)
            {
                minVal = x;
            }

            comparisons++;
            if (x > maxVal)
            {
                maxVal = x;
            }
        }

        // Set offset if negatives exist
        offset = minVal < 0 ? minVal : 0;
        // The maximum key (after shifting) is maxVal - offset
        exp    = 1;
        maxKey = maxVal - offset;
    }

    if (values.size() < 2)
    {
        return true;
    }

    // Process each digit (as long as there's a significant digit left)
    if (maxKey / exp > 0)
    {
        // Create bucket counts for digits 0 through 9
        std::vector<long long> bucket(10, 0);
        for (const auto& v : values)
        {
            const auto x = static_cast<long long>(v.getValue());
            arrayAccesses++;
            const long long key = x - offset; // Shift the key
            bucket[key / exp % 10]++;
        }

        // Convert counts to positions
        for (int i = 1; i < 10; i++)
        {
            bucket[i] += bucket[i - 1];
        }

        // Build an output array back-to-front, which is what keeps the pass stable
        std::vector<Value> output(values.size());
        for (auto i = static_cast<std::ptrdiff_t>(values.size()) - 1; i >= 0; i--)
        {
            const auto x = static_cast<long long>(values[i].getValue());
            arrayAccesses++; // Access for values[i].getValue()
            const long long key                          = x - offset;
            const long long digit                        = key / exp % 10;
            output[static_cast<size_t>(--bucket[digit])] = values[i];
        }

        values = std::move(output);
        playTone(static_cast<float>(exp), duration_ms);
        exp *= 10;

        return maxKey / exp == 0;
    }

    return true;
}
