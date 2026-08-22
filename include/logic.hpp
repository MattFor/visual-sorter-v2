//
// Created by MattFor on 31.03.2025.
//

#ifndef LOGIC_HPP
#define LOGIC_HPP

#include <array>
#include <vector>
#include <functional>

#include <GLFW/glfw3.h>

#include "Value.h"

enum class VALUE_TYPE : int
{
    FLOAT,
    INTEGER
};

enum class PERFORMANCE_MODE : int
{
    MIXED,
    NEGATIVES,
    POSITIVES,

    SORTED,
    REVERSED
};

enum class MODE : int
{
    IDLE,
    SORTING,
    SETTINGS,
    COMPLETED,
    RANDOMIZING
};

enum class ALGORITHM : int
{
    BUBBLE = 1,
    INSERTION,
    SELECTION,
    QUICKSORT,
    SHELL,
    HEAP,
    RADIX,
    COCKTAIL,
    BOGO,
    TIMSORT,
    GNOMESORT,
    SPREADSORT
};

inline constexpr int ALGORITHM_COUNT        = 12;
inline constexpr int PERFORMANCE_MODE_COUNT = 5;

struct Settings
{
    bool automatic    = true;
    bool soundEnabled = false;

    int numValues    = 100;
    int windowWidth  = 0;
    int windowHeight = 480;

    float barWidth     = 0.0f;
    float delaySeconds = 0.0f;

    ALGORITHM algorithm = ALGORITHM::BUBBLE;

    bool performanceMeasurement = false;
    bool multipleTests          = false;
};

// One step of an algorithm
using SortingAlgorithm = std::function<bool(std::vector<Value>&, int&, int&, int)>;

// Everything the program needs to know about one algorithm
struct SortConfig
{
    ALGORITHM        algorithm;
    SortingAlgorithm func;
    float            delay; // Seconds between steps that looks best for this algorithm
    const char*      name;
    const char*      complexity;
    const char*      speed;
};

// Ordered by menu number
const std::array<SortConfig, ALGORITHM_COUNT>& algorithm_table();
const SortConfig*                              find_algorithm(ALGORITHM algorithm);
const char*                                    performance_mode_name(PERFORMANCE_MODE mode);

bool console_input_closed();

SortingAlgorithm read_settings(Settings& settings, std::vector<Value>& values, float& minimum, float& maximum, bool repeating);

// Builds a data set for the benchmark
std::vector<Value> generate_values(PERFORMANCE_MODE testType, int numValues, VALUE_TYPE valueType);

// Recomputes the drawing/pitch range
void refresh_value_range(const std::vector<Value>& values, float& minimum, float& maximum);

// In case the user resized the window adjust the width of our bars
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

// Update the bars if the width has been changed
void update_bar_positions(std::vector<Value>& values, int windowWidth);

void draw_values(const std::vector<Value>& values, float barWidth, float windowHeight, float minimum, float maximum, MODE mode, int step, int toneDuration);

void print_values(const std::vector<Value>& values);

#endif // LOGIC_HPP
