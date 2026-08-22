//
// Created by MattFor on 22.08.2026.
//

#include <string>
#include <random>
#include <vector>
#include <algorithm>
#include <iostream>
#include <functional>

#include "../algorithms/sorting_algorithms.h"

namespace
{
    using Step = std::function<bool(std::vector<Value>&, int&, int&, int)>;

    int g_failures = 0;

    std::vector<float> plain(const std::vector<Value>& values)
    {
        std::vector<float> out;
        out.reserve(values.size());

        for (const auto& v : values)
        {
            out.push_back(v.getValue());
        }

        return out;
    }

    std::vector<Value> wrap(const std::vector<float>& raw)
    {
        std::vector<Value> out;
        out.reserve(raw.size());

        for (const float v : raw)
        {
            out.emplace_back(v, 0.0f);
        }

        return out;
    }

    void check(const bool condition, const std::string& what)
    {
        if (condition)
        {
            return;
        }

        std::cout << "  FAIL: " << what << '\n';
        g_failures++;
    }

    // Drives one algorithm to completion and verifies the outcome.
    void run_case(const std::string& name, const Step& step, const std::vector<float>& input)
    {
        begin_new_sort();

        std::vector<Value> values   = wrap(input);
        std::vector<float> expected = input;
        std::ranges::sort(expected);

        int accesses    = 0;
        int comparisons = 0;

        // Generous ceiling: enough for O(n^2) algorithms, low enough to catch a hang.
        const long long limit = 200LL * static_cast<long long>(input.size() + 2) * static_cast<long long>(input.size() + 2) + 100000LL;

        long long steps = 0;
        while (!step(values, accesses, comparisons, -1))
        {
            if (++steps > limit)
            {
                check(false, name + " did not finish (" + std::to_string(input.size()) + " values)");
                return;
            }
        }

        const std::vector<float> actual = plain(values);
        check(actual.size() == expected.size(), name + " changed the element count");
        check(actual == expected, name + " left the array unsorted (" + std::to_string(input.size()) + " values)");
    }

    std::vector<float> make_input(const std::string& kind, const size_t n, std::mt19937& rng)
    {
        std::vector<float> v(n);

        if (kind == "sorted")
        {
            for (size_t i = 0; i < n; i++)
            {
                v[i] = static_cast<float>(i);
            }
        }
        else if (kind == "reversed")
        {
            for (size_t i = 0; i < n; i++)
            {
                v[i] = static_cast<float>(n - i);
            }
        }
        else if (kind == "equal")
        {
            std::ranges::fill(v, 42.0f);
        }
        else if (kind == "negative")
        {
            std::uniform_int_distribution dist(-5000, -1);
            for (size_t i = 0; i < n; i++)
            {
                v[i] = static_cast<float>(dist(rng));
            }
        }
        else if (kind == "twovalues")
        {
            std::uniform_int_distribution dist(0, 1);
            for (size_t i = 0; i < n; i++)
            {
                v[i] = static_cast<float>(dist(rng));
            }
        }
        else // mixed
        {
            std::uniform_int_distribution dist(-5000, 5000);
            for (size_t i = 0; i < n; i++)
            {
                v[i] = static_cast<float>(dist(rng));
            }
        }

        return v;
    }
}

int main()
{
    std::mt19937 rng(20250401u);

    const std::vector<std::pair<std::string, Step>> algorithms = {
        {
            "Bubble Sort",
            bubble_sort_step
        },
        {
            "Insertion Sort",
            insertion_sort_step
        },
        {
            "Selection Sort",
            selection_sort_step
        },
        {
            "Quicksort",
            quicksort_step
        },
        {
            "Shell Sort",
            shell_sort_step
        },
        {
            "Heap Sort",
            heap_sort_step
        },
        {
            "Radix LSD Bucket Sort",
            radix_lsd_bucket_sort_step
        },
        {
            "Cocktail Sort",
            cocktail_sort_step
        },
        {
            "Timsort",
            timsort_step
        },
        {
            "Gnome Sort",
            gnome_sort_step
        },
        {
            "Spreadsort",
            spreadsort_step
        }
    };

    const std::vector<std::string> kinds = {
        "mixed",
        "sorted",
        "reversed",
        "equal",
        "negative",
        "twovalues"
    };

    const std::vector<size_t> sizes = {
        0,
        1,
        2,
        3,
        5,
        17,
        64,
        100,
        257
    };

    for (const auto& [name, step] : algorithms)
    {
        std::cout << name << '\n';

        for (const auto& kind : kinds)
        {
            for (const size_t n : sizes)
            {
                run_case(name + " / " + kind, step, make_input(kind, n, rng));
            }
        }

        // Abandoning a sort part-way must not leak state into the next one.
        begin_new_sort();
        std::vector<Value> abandoned = wrap(make_input("mixed", 200, rng));
        int                a         = 0, c = 0;
        for (int i = 0; i < 50; i++)
        {
            step(abandoned, a, c, -1);
        }

        run_case(name + " / after abandoned run", step, make_input("mixed", 40, rng));
        run_case(name + " / same size restart", step, make_input("mixed", 40, rng));
    }

    // Bogo sort is only tractable on tiny inputs
    std::cout << "Bogo Sort\n";
    for (const size_t n : {
             size_t{
                 0
             },
             size_t{
                 1
             },
             size_t{
                 2
             },
             size_t{
                 3
             },
             size_t{
                 5
             }
         })
    {
        run_case("Bogo Sort", bogo_sort_step, make_input("mixed", n, rng));
    }

    // Randomising must keep every element, only reorder them
    std::cout << "Randomize\n";
    {
        begin_new_sort();
        std::vector<Value> values = wrap(make_input("mixed", 128, rng));
        std::vector<float> before = plain(values);

        int       a     = 0, c = 0;
        long long steps = 0;
        while (!randomize_step(values, a, c, -1))
        {
            if (++steps > 10000)
            {
                check(false, "randomize_step did not finish");
                break;
            }
        }

        std::vector<float> after = plain(values);
        std::ranges::sort(before);
        std::ranges::sort(after);
        check(before == after, "randomize_step lost or duplicated elements");
    }

    if (g_failures == 0)
    {
        std::cout << "\nAll sorting checks passed.\n";
        return 0;
    }

    std::cout << "\n" << g_failures << " check(s) failed.\n";
    return 1;
}
