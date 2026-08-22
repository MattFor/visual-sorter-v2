//
// Created by MattFor on 22.08.2026.
//

#include <chrono>
#include <string>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <filesystem>
#include <unordered_set>

#include "../include/benchmark.hpp"
#include "../include/logic.hpp"
#include "../include/sort_state.hpp"

namespace
{
    // Bogo sort would not finish any of these in the lifetime of the universe
    const std::unordered_set<int> EXCLUDED = {
        static_cast<int>(ALGORITHM::BOGO)
    };

    const std::vector<int> MULTI_SIZES = {
        10,
        50,
        100,
        300,
        750,
        1000,
        3000,
        4500,
        6000,
        7000,
        8000,
        9000,
        10000
    };

    /**
     * The CSV lands next to the plotting script rather than wherever the binary
     * happens to have been launched from, so "cmake --build" layouts and an
     * installed copy both end up writing to the same place.
     */
    std::filesystem::path locate_results_directory()
    {
        namespace fs = std::filesystem;

        std::error_code error;
        fs::path        directory = fs::current_path(error);
        if (error)
        {
            return "results";
        }

        // Walk up a few levels looking for the checkout's results/ folder
        for (int depth = 0; depth < 4; ++depth)
        {
            if (fs::exists(directory / "results", error))
            {
                return directory / "results";
            }

            if (!directory.has_parent_path() || directory.parent_path() == directory)
            {
                break;
            }

            directory = directory.parent_path();
        }

        directory = fs::current_path(error) / "results";
        fs::create_directories(directory, error);

        return directory;
    }

    bool is_sorted_ascending(const std::vector<Value>& values)
    {
        return std::ranges::is_sorted(values, {}, &Value::getValue);
    }

    // Tries python3 first: on most Linux distributions "python" no longer exists
    bool run_plotting_script(const std::filesystem::path& csvPath)
    {
        namespace fs = std::filesystem;

        const fs::path script = csvPath.parent_path().parent_path() / "plot_results.py";
        if (!fs::exists(script))
        {
            std::cerr << "Could not find " << script << ".\n";
            return false;
        }

        for (const char* interpreter : {
                 "python3",
                 "python"
             })
        {
            const std::string command = std::string(interpreter) + " \"" + script.string() + "\" \"" + csvPath.string() + "\"";

            if (std::system(command.c_str()) == 0)
            {
                return true;
            }
        }

        return false;
    }
}

int run_performance_measurement(Settings& settings)
{
    std::vector<int> sizes;
    if (settings.multipleTests)
    {
        sizes = MULTI_SIZES;
    }
    else
    {
        sizes.push_back(settings.numValues);
    }

    // Results keyed by algorithm, in menu order, as (TestType, ArraySize, Duration_ms)
    struct Measurement
    {
        std::string testType;
        int         arraySize;
        double      durationMs;
    };

    std::vector<std::pair<const SortConfig*, std::vector<Measurement>>> results;

    int totalTests = 0;
    for (const auto& config : algorithm_table())
    {
        if (!EXCLUDED.contains(static_cast<int>(config.algorithm)))
        {
            totalTests += PERFORMANCE_MODE_COUNT * static_cast<int>(sizes.size());
        }
    }

    int currentTest  = 0;
    int unsortedRuns = 0;

    for (const auto& config : algorithm_table())
    {
        if (EXCLUDED.contains(static_cast<int>(config.algorithm)))
        {
            continue;
        }

        std::vector<Measurement> algorithmResults;

        for (const int size : sizes)
        {
            for (int i = 0; i < PERFORMANCE_MODE_COUNT; i++)
            {
                const auto mode = static_cast<PERFORMANCE_MODE>(i);
                currentTest++;

                std::cout << "Running test " << std::setw(4) << currentTest << " of " << totalTests << " | " << std::left << std::setw(22) << config.name << " | " << std::setw(15) << performance_mode_name(mode) << " | Array Size = " << std::right << size << '\n';

                std::vector<Value> testValues = generate_values(mode, size, VALUE_TYPE::INTEGER);

                int arrayAccesses = 0;
                int comparisons   = 0;

                // Every algorithm keeps its progress in statics, so the previous
                // run has to be invalidated before this one starts
                begin_new_sort();

                const auto startTime = std::chrono::high_resolution_clock::now();

                // A negative duration mutes the tones the visualiser would play
                while (!config.func(testValues, arrayAccesses, comparisons, -1))
                {
                    // Loop until sorting is complete
                }

                const auto                                      endTime  = std::chrono::high_resolution_clock::now();
                const std::chrono::duration<double, std::milli> duration = endTime - startTime;

                // A timing for an array that did not come out sorted is worthless
                if (!is_sorted_ascending(testValues))
                {
                    std::cerr << "  WARNING: " << config.name << " did not sort the array.\n";
                    unsortedRuns++;
                }

                algorithmResults.push_back({
                    performance_mode_name(mode),
                    size,
                    duration.count()
                });
                std::cout << "> " << performance_mode_name(mode) << ", Array Size = " << size << ": " << duration.count() << " ms" << '\n';
            }
        }

        results.emplace_back(&config, std::move(algorithmResults));
    }

    std::cout << "\nPerformance Measurement Results:\n";
    for (const auto& [config, algorithmResults] : results)
    {
        std::cout << config->name << " (" << config->complexity << "):\n";
        for (const auto& [testType, arraySize, durationMs] : algorithmResults)
        {
            std::cout << "> " << testType << ", Array Size = " << arraySize << ": " << durationMs << " ms" << '\n';
        }
    }

    // Save results to file in a csv-able format
    const std::filesystem::path resultsDirectory = locate_results_directory();
    const std::filesystem::path filename         = resultsDirectory / ( settings.multipleTests ? "performance_results_multi.txt" : "performance_results.txt" );

    if (std::ofstream outfile(filename); outfile.is_open())
    {
        outfile << "Algorithm,TestType,ArraySize,Duration_ms\n";
        for (const auto& [config, algorithmResults] : results)
        {
            for (const auto& [testType, arraySize, durationMs] : algorithmResults)
            {
                outfile << config->name << "," << testType << "," << arraySize << "," << durationMs << "\n";
            }
        }

        std::cout << "\nResults saved to " << filename << "\n";
    }
    else
    {
        std::cerr << "Error opening " << filename << " for writing results.\n";
        return 1;
    }

    if (unsortedRuns > 0)
    {
        std::cerr << unsortedRuns << " run(s) did not produce a sorted array.\n";
    }

    if (!console_input_closed())
    {
        std::cout << "\nWould you like to draw the graphs? (y/n):\n";
        std::string answer;
        if (std::getline(std::cin, answer) && !answer.empty() && ( answer[0] == 'y' || answer[0] == 'Y' ))
        {
            if (!run_plotting_script(filename))
            {
                std::cerr << "Error running the Python plotting script.\n";
            }
        }

        std::cout << "Press Enter to close performance monitor...";
        std::string ignored;
        std::getline(std::cin, ignored);
    }

    return unsortedRuns == 0 ? 0 : 1;
}
