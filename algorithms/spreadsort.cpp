//
// Created by MattFor on 31.03.2025.
//

#include <cmath>
#include <vector>
#include <algorithm>

#include "sorting_algorithms.h"

bool spreadsort_step(std::vector<Value>& values, int& arrayAccesses, int& comparisons, const int duration_ms)
{
    enum Phase { INIT, DISTRIBUTE, SORT_BUCKETS, MERGE, DONE };

    static constexpr int bucket_count = 10;

    static std::uint64_t                   generation = 0;
    static Phase                           phase      = INIT;
    static float                           global_min = 0.0f;
    static float                           global_max = 0.0f;
    static std::vector<std::vector<Value>> buckets;

    static size_t distribution_index = 0; // index for distributing values into buckets
    static size_t current_bucket     = 0; // bucket currently being insertion sorted
    static size_t sort_i             = 1; // outer insertion sort index inside that bucket
    static size_t sort_j             = 1; // inner index, the element being shifted left
    static size_t merge_bucket       = 0; // bucket currently being copied back
    static size_t merge_offset       = 0; // where that bucket starts in the output

    // Re-initialize whenever a new sort has been started
    if (sorting_state_stale(generation))
    {
        phase = INIT;
        buckets.clear();
        distribution_index = 0;
        current_bucket     = 0;
        sort_i             = 1;
        sort_j             = 1;
        merge_bucket       = 0;
        merge_offset       = 0;
    }

    const size_t n = values.size();
    if (n < 2)
    {
        return true;
    }

    // 1. INIT Phase; Compute the global range the buckets span
    if (phase == INIT)
    {
        global_min = values[0].getValue();
        global_max = global_min;
        arrayAccesses++; // access for values[0]

        for (size_t i = 1; i < n; i++)
        {
            const float v = values[i].getValue();
            arrayAccesses++; // access for values[i]

            comparisons++; // compare v with global_min
            if (v < global_min)
            {
                global_min = v;
            }

            comparisons++; // compare v with global_max
            if (v > global_max)
            {
                global_max = v;
            }
        }

        buckets.assign(bucket_count, {});
        distribution_index = 0;
        phase              = DISTRIBUTE;

        return false;
    }

    // 2. DISTRIBUTE Phase; Place each value into a bucket
    if (phase == DISTRIBUTE)
    {
        if (distribution_index < n)
        {
            const float v = values[distribution_index].getValue();
            arrayAccesses++; // access for values[distribution_index]

            size_t bucket_idx = 0;
            if (global_max > global_min)
            {
                const float position = ( v - global_min ) / ( global_max - global_min );
                bucket_idx           = static_cast<size_t>(position * static_cast<float>(bucket_count));
                bucket_idx           = std::min<size_t>(bucket_idx, bucket_count - 1);
            }

            buckets[bucket_idx].push_back(values[distribution_index]);
            distribution_index++;

            return false;
        }

        // Distribution complete: prepare to sort each bucket
        current_bucket = 0;
        sort_i         = 1;
        sort_j         = 1;
        phase          = SORT_BUCKETS;

        return false;
    }

    // 3. SORT_BUCKETS Phase; Incremental insertion sort in each bucket
    if (phase == SORT_BUCKETS)
    {
        while (current_bucket < buckets.size())
        {
            std::vector<Value>& bucket = buckets[current_bucket];

            // This bucket is done, move on to the next one
            if (sort_i >= bucket.size())
            {
                current_bucket++;
                sort_i = 1;
                sort_j = 1;
                continue;
            }

            // Still shifting the current element towards its place
            if (sort_j > 0)
            {
                const float leftVal = bucket[sort_j - 1].getValue();
                arrayAccesses++; // read the left element
                const float curVal = bucket[sort_j].getValue();
                arrayAccesses++; // read current element

                comparisons++;
                if (leftVal > curVal)
                {
                    std::swap(bucket[sort_j - 1], bucket[sort_j]);
                    arrayAccesses += 2;
                    playTone(bucket[sort_j - 1].getValue(), duration_ms);
                    sort_j--; // continue shifting this element left

                    return false;
                }
            }

            // The element is in place, start on the next one
            sort_i++;
            sort_j = sort_i;

            return false;
        }

        // All buckets sorted, copy them back
        merge_bucket = 0;
        merge_offset = 0;
        phase        = MERGE;

        return false;
    }

    // 4. MERGE Phase; Concatenate the sorted buckets back into the array
    if (phase == MERGE)
    {
        if (merge_bucket < buckets.size())
        {
            const std::vector<Value>& bucket = buckets[merge_bucket];
            for (size_t i = 0; i < bucket.size() && merge_offset + i < n; i++)
            {
                values[merge_offset + i] = bucket[i];
                arrayAccesses            += 2;
            }

            if (!bucket.empty())
            {
                playTone(bucket.front().getValue(), duration_ms);
            }

            merge_offset += bucket.size();
            merge_bucket++;

            return false;
        }

        buckets.clear();
        phase = DONE;

        return true;
    }

    return true;
}
