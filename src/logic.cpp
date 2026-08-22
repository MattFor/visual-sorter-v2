//
// Created by MattFor on 22.08.2026.
//

// Draw the bars in white instead of the default light blue while sorting
#define USE_WHITE 0

#include <cctype>
#include <random>
#include <string>
#include <sstream>
#include <iostream>
#include <algorithm>

#include "../include/logic.hpp"
#include "../include/sound.hpp"
#include "../algorithms/sorting_algorithms.h"

namespace
{
    // The spread benchmark data is generated over. Deliberately independent of the
    // window size: the benchmark never opens a window, and deriving it from an
    // unset window height used to collapse every "sorted" data set to a constant.
    constexpr double VALUE_SPREAD = 32000.0;

    bool g_consoleClosed = false;

    std::mt19937& generator()
    {
        static std::mt19937 engine(std::random_device{}());
        return engine;
    }

    std::string read_line(const std::string& prompt)
    {
        // Once the stream is gone there is nobody left to read the prompt either
        if (g_consoleClosed)
        {
            return {};
        }

        std::cout << prompt << std::flush;

        std::string input;
        if (!std::getline(std::cin, input))
        {
            // Piped input ran out or the console was closed. Carrying on would
            // spin at full speed re-asking a stream that can never answer.
            g_consoleClosed = true;
            return {};
        }

        return input;
    }

    bool get_yes_no(const std::string& prompt, const bool defaultValue)
    {
        const std::string input = read_line(prompt);
        if (input.empty())
        {
            return defaultValue;
        }

        switch (std::tolower(static_cast<unsigned char>(input.front())))
        {
            case 'y':
                return true;
            case 'n':
                return false;
            default:
                return defaultValue;
        }
    }

    // Unparseable input falls back to the default rather than silently becoming 0
    template <typename T>
    T get_number(const std::string& prompt, const T defaultValue)
    {
        const std::string input = read_line(prompt);
        if (input.empty())
        {
            return defaultValue;
        }

        T                  parsed{};
        std::istringstream stream(input);
        if (!( stream >> parsed ))
        {
            std::cout << "Could not read that as a number, using " << defaultValue << ".\n";
            return defaultValue;
        }

        return parsed;
    }

    void print_algorithm_menu()
    {
        std::cout << "Choose a sorting algorithm:\n";

        for (const auto& config : algorithm_table())
        {
            const int number = static_cast<int>(config.algorithm);
            std::cout << ( number < 10 ? " " : "" ) << number << " - " << config.name;

            // Pad to a fixed column so the speed labels line up regardless of name length
            const auto width = static_cast<int>(std::string(config.name).size());
            std::cout << std::string(static_cast<size_t>(std::max(1, 26 - width)), ' ') << config.speed << '\n';
        }
    }
}

const std::array<SortConfig, ALGORITHM_COUNT>& algorithm_table()
{
    // Ordered by menu number so both the menu and the benchmark are deterministic
    static const std::array<SortConfig, ALGORITHM_COUNT> table = {
        {
            {
                ALGORITHM::BUBBLE,
                bubble_sort_step,
                0.0001f,
                "Bubble Sort",
                "O(n^2)",
                "Slow"
            },
            {
                ALGORITHM::INSERTION,
                insertion_sort_step,
                0.01f,
                "Insertion Sort",
                "O(n^2) worst | O(n) best",
                "Fast"
            },
            {
                ALGORITHM::SELECTION,
                selection_sort_step,
                0.00001f,
                "Selection Sort",
                "O(n^2)",
                "Fast"
            },
            {
                ALGORITHM::QUICKSORT,
                quicksort_step,
                0.01f,
                "Quicksort",
                "O(n log n) avg | O(n^2) worst",
                "Fast"
            },
            {
                ALGORITHM::SHELL,
                shell_sort_step,
                0.001f,
                "Shell Sort",
                "O(n log^2 n)",
                "Average"
            },
            {
                ALGORITHM::HEAP,
                heap_sort_step,
                0.008f,
                "Heap Sort",
                "O(n log n)",
                "Turbo"
            },
            {
                ALGORITHM::RADIX,
                radix_lsd_bucket_sort_step,
                1.5f,
                "Radix LSD Bucket Sort",
                "O(nk)",
                "Turbo"
            },
            {
                ALGORITHM::COCKTAIL,
                cocktail_sort_step,
                0.00092f,
                "Cocktail Sort",
                "O(n^2)",
                "Moderate"
            },
            {
                ALGORITHM::BOGO,
                bogo_sort_step,
                0.00001f,
                "Bogo Sort",
                "O(n!)",
                "Never ending"
            },
            {
                ALGORITHM::TIMSORT,
                timsort_step,
                0.5f,
                "Timsort",
                "O(n) best | O(n log n) avg",
                "Turbo"
            },
            {
                ALGORITHM::GNOMESORT,
                gnome_sort_step,
                0.0001f,
                "Gnome Sort",
                "O(n^2) worst | O(n) best",
                "Average"
            },
            {
                ALGORITHM::SPREADSORT,
                spreadsort_step,
                0.01f,
                "Spreadsort",
                "near-linear",
                "Turbo"
            }
        }
    };

    return table;
}

const SortConfig* find_algorithm(const ALGORITHM algorithm)
{
    const int index = static_cast<int>(algorithm) - 1;
    if (index < 0 || index >= ALGORITHM_COUNT)
    {
        return nullptr;
    }

    return &algorithm_table()[static_cast<size_t>(index)];
}

const char* performance_mode_name(const PERFORMANCE_MODE mode)
{
    switch (mode)
    {
        case PERFORMANCE_MODE::MIXED:
            return "Mixed";
        case PERFORMANCE_MODE::NEGATIVES:
            return "All Negative";
        case PERFORMANCE_MODE::POSITIVES:
            return "All Positive";
        case PERFORMANCE_MODE::SORTED:
            return "Already Sorted";
        case PERFORMANCE_MODE::REVERSED:
            return "Reverse Sorted";
    }

    return "Unknown";
}

bool console_input_closed()
{
    return g_consoleClosed;
}

SortingAlgorithm read_settings(Settings& settings, std::vector<Value>& values, float& minimum, float& maximum, const bool repeating)
{
    constexpr int MIN_VALUES = 2;
    constexpr int MAX_VALUES = 100000;
    constexpr int MIN_EXTENT = 160;
    constexpr int MAX_EXTENT = 7680;

    if (!repeating)
    {
        settings.performanceMeasurement = get_yes_no("Do you want to start in performance measurement mode? (y/n | default: n):\n", false);

        // Performance measurement never opens a window, so it can stop asking here
        if (settings.performanceMeasurement)
        {
            settings.multipleTests = get_yes_no("Do you want to run multi-size analysis? (y/n | default: n):\n", false);

            if (!settings.multipleTests)
            {
                settings.numValues = std::clamp(get_number("Enter the number of values to sort (default: 100):\n", 100), MIN_VALUES, MAX_VALUES);
            }

            return nullptr;
        }
    }

    const int previousCount = repeating ? settings.numValues : 100;
    settings.numValues      = std::clamp(get_number("Enter the number of values to sort (default: " + std::to_string(previousCount) + "):\n", previousCount), MIN_VALUES, MAX_VALUES);

    if (!repeating)
    {
        const int requestedWidth = get_number("Enter window width (default: auto-adjust):\n", -1);
        settings.windowWidth     = requestedWidth <= 0 ? -1 : std::clamp(requestedWidth, MIN_EXTENT, MAX_EXTENT);

        settings.windowHeight = std::clamp(get_number("Enter window height (default: 480):\n", 480), MIN_EXTENT / 2, MAX_EXTENT);

        settings.soundEnabled = get_yes_no("Do you want to have sound? (y/n | default: n):\n", false);
    }

    // Automatic window width calculation based on number of values
    constexpr int defaultBarWidth = 10;
    if (settings.windowWidth <= 0)
    {
        const long long autoWidth = static_cast<long long>(settings.numValues) * defaultBarWidth;
        settings.windowWidth      = static_cast<int>(std::min<long long>(autoWidth, 1920));
        settings.windowWidth      = std::max(settings.windowWidth, MIN_EXTENT);
    }

    settings.barWidth = static_cast<float>(settings.windowWidth) / static_cast<float>(settings.numValues);

    settings.automatic = get_yes_no("Do you want to enable auto sorting? (y/n | default: y):\n", true);

    if (settings.automatic)
    {
        settings.delaySeconds = get_number("Enter delay between steps in seconds (default: automatic - for best viewing experience):\n", -1.0f);
    }
    else
    {
        // Manual stepping advances on Enter, so there is nothing to wait for
        settings.delaySeconds = 0.0f;
    }

    // Regenerate only when the data set actually has to change, so switching
    // algorithms lets you compare them on exactly the same numbers
    if (values.size() != static_cast<size_t>(settings.numValues))
    {
        std::uniform_int_distribution distribution(10, std::max(11, settings.windowHeight - 10));

        values.clear();
        values.reserve(static_cast<size_t>(settings.numValues));
        for (int i = 0; i < settings.numValues; ++i)
        {
            values.emplace_back(distribution(generator()), static_cast<float>(i) * settings.barWidth);
        }
    }

    refresh_value_range(values, minimum, maximum);

    if (!g_consoleClosed)
    {
        print_algorithm_menu();
    }

    const int         choice = get_number("", static_cast<int>(ALGORITHM::BUBBLE));
    const SortConfig* config = find_algorithm(static_cast<ALGORITHM>(choice));

    if (config == nullptr)
    {
        std::cout << "Invalid choice. Defaulting to Bubble Sort.\n";
        config = find_algorithm(ALGORITHM::BUBBLE);
    }

    settings.algorithm = config->algorithm;

    if (settings.automatic && settings.delaySeconds < 0.0f)
    {
        settings.delaySeconds = config->delay;
    }

    std::cout << "Using " << config->name << " (" << config->complexity << ").\n";

    // A fresh sort has to start from a clean slate; see sort_state.hpp
    begin_new_sort();

    return config->func;
}

std::vector<Value> generate_values(const PERFORMANCE_MODE testType, const int numValues, const VALUE_TYPE valueType)
{
    std::vector<Value> vals;
    if (numValues <= 0)
    {
        return vals;
    }

    vals.reserve(static_cast<size_t>(numValues));

    auto append = [&](const double raw)
    {
        if (valueType == VALUE_TYPE::INTEGER)
        {
            vals.emplace_back(static_cast<int>(raw), 0.0f);
        }
        else
        {
            vals.emplace_back(static_cast<float>(raw), 0.0f);
        }
    };

    std::uniform_real_distribution distribution(-VALUE_SPREAD, VALUE_SPREAD);

    // Spread the ordered data sets over the same range as the random ones so the
    // measurements stay comparable across test types
    const double stride = numValues > 1 ? 2.0 * VALUE_SPREAD / ( numValues - 1 ) : 0.0;

    switch (testType)
    {
        case PERFORMANCE_MODE::POSITIVES:
            for (int i = 0; i < numValues; ++i)
            {
                append(std::abs(distribution(generator())));
            }
            break;

        case PERFORMANCE_MODE::NEGATIVES:
            for (int i = 0; i < numValues; ++i)
            {
                append(-std::abs(distribution(generator())));
            }
            break;

        case PERFORMANCE_MODE::MIXED:
            for (int i = 0; i < numValues; ++i)
            {
                append(distribution(generator()));
            }
            break;

        case PERFORMANCE_MODE::SORTED:
            for (int i = 0; i < numValues; ++i)
            {
                append(-VALUE_SPREAD + i * stride);
            }
            break;

        case PERFORMANCE_MODE::REVERSED:
            for (int i = 0; i < numValues; ++i)
            {
                append(VALUE_SPREAD - i * stride);
            }
            break;
    }

    return vals;
}

void refresh_value_range(const std::vector<Value>& values, float& minimum, float& maximum)
{
    if (values.empty())
    {
        minimum = 0.0f;
        maximum = 1.0f;
        return;
    }

    minimum = values.front().getValue();
    maximum = minimum;

    for (const auto& v : values)
    {
        minimum = std::min(minimum, v.getValue());
        maximum = std::max(maximum, v.getValue());
    }

    audio_set_value_range(minimum, maximum);
}

void framebuffer_size_callback(GLFWwindow* window, const int width, const int height)
{
    if (auto* settings = static_cast<Settings*>(glfwGetWindowUserPointer(window)))
    {
        settings->windowWidth  = std::max(width, 1);
        settings->windowHeight = std::max(height, 1);
    }

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void update_bar_positions(std::vector<Value>& values, const int windowWidth)
{
    if (values.empty())
    {
        return;
    }

    const float barWidth = static_cast<float>(windowWidth) / static_cast<float>(values.size());
    for (size_t i = 0; i < values.size(); ++i)
    {
        values[i].setX(static_cast<float>(i) * barWidth);
    }
}

void draw_values(const std::vector<Value>& values, const float barWidth, const float windowHeight, const float minimum, const float maximum, const MODE mode, const int step, const int toneDuration)
{
    // Bars grow from zero for the usual all-positive data and from the most
    // negative value otherwise, so nothing ends up drawn upside down or off screen
    const float baseline = std::min(0.0f, minimum);
    const float span     = maximum - baseline;

    // The finished sweep highlights one bar per frame; playing a tone for every
    // already-green bar as well would queue thousands of them per frame
    if (mode == MODE::COMPLETED && step >= 0 && step < static_cast<int>(values.size()))
    {
        playTone(values[static_cast<size_t>(step)].getValue(), toneDuration);
    }

    int i = 0;
    for (const auto& v : values)
    {
        if (mode == MODE::COMPLETED)
        {
            if (i == step)
            {
                glColor3f(1.0f, 0.0f, 1.0f); // Magenta (Purple)
            }
            else if (i < step)
            {
                glColor3f(0.0f, 1.0f, 0.0f); // Green
            }
            else
            {
                glColor3f(1.0f, 1.0f, 1.0f); // White
            }
        }
        else if (mode == MODE::RANDOMIZING)
        {
            glColor3f(1.0f, 0.0f, 0.0f); // Red
        }
        else if (mode == MODE::SORTING)
        {
#if USE_WHITE
            glColor3f(1.0f, 1.0f, 1.0f); // White
#else
            glColor3f(0.2f, 0.7f, 1.0f); // Light blue
#endif
        }
        else
        {
            glColor3f(0.2f, 0.7f, 1.0f); // Light blue
        }

        const float x          = v.getX();
        const float normalised = span > 0.0f ? ( v.getValue() - baseline ) / span : 1.0f;
        const float height     = normalised * 0.8f * windowHeight;

        // Draw triangles since it's faster than quads
        glBegin(GL_TRIANGLES);
        glVertex2f(x, 0.0f);
        glVertex2f(x + barWidth, 0.0f);
        glVertex2f(x + barWidth, height);

        glVertex2f(x, 0.0f);
        glVertex2f(x + barWidth, height);
        glVertex2f(x, height);
        glEnd();

        i++;
    }
}

void print_values(const std::vector<Value>& values)
{
    std::cout << "Current values: ";
    for (const auto& v : values)
    {
        std::cout << v.getValue() << " ";
    }

    std::cout << "\n";
}
