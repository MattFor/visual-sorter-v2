//
// Created by MattFor on 31.03.2025.
//

#ifndef SORT_STATE_HPP
#define SORT_STATE_HPP

#include <cstdint>

void begin_new_sort();

bool sorting_state_stale(std::uint64_t& seen);

#endif // SORT_STATE_HPP
