//
// Created by MattFor on 22.08.2026.
//

#include "../include/sort_state.hpp"

namespace
{
    std::uint64_t g_generation = 1;
}

void begin_new_sort()
{
    ++g_generation;
}

bool sorting_state_stale(std::uint64_t& seen)
{
    if (seen == g_generation)
    {
        return false;
    }

    seen = g_generation;
    return true;
}
