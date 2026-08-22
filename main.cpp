//
// Created by MattFor on 31.03.2025.
//

#include <chrono>
#include <vector>
#include <iostream>
#include <algorithm>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "include/logic.hpp"
#include "include/sound.hpp"
#include "include/benchmark.hpp"
#include "algorithms/sorting_algorithms.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    // Show the settings menu again after this long without any input
    constexpr int IDLE_SECONDS = 10;

    // Upper bound on the work one frame may do, so a fast algorithm on a huge
    // array can never stall the window past a frame
    constexpr int    MAX_STEPS_PER_FRAME       = 20000;
    constexpr double FRAME_STEP_BUDGET_SECONDS = 0.006;

    // Scrambling is not the thing being measured, so it always takes about as
    // long regardless of how many bars there are
    constexpr double RANDOMIZE_SECONDS = 1.5;

    // Rising-edge detector: without one, a held key retriggers every single frame
    class KeyLatch
    {
        bool m_wasDown = false;

    public:
        bool pressed(GLFWwindow* window, const int key)
        {
            const bool down = glfwGetKey(window, key) == GLFW_PRESS;
            const bool edge = down && !m_wasDown;
            m_wasDown       = down;

            return edge;
        }
    };

    void glfw_error_callback(const int error, const char* description)
    {
        std::cerr << "GLFW error " << error << ": " << ( description != nullptr ? description : "" ) << '\n';
    }
}

int main()
{
    Settings           settings{};
    std::vector<Value> values;

    float minimumValue = 0.0f;
    float maximumValue = 1.0f;

    // Read the settings and get the initial sorting function
    SortingAlgorithm sortingStep = read_settings(settings, values, minimumValue, maximumValue, false);

    if (settings.performanceMeasurement)
    {
        return run_performance_measurement(settings);
    }

    if (!sortingStep)
    {
        std::cerr << "No algorithm selected, nothing to do.\n";
        return 1;
    }

    // Audio is optional: if the device cannot be opened the visualiser runs silently
    if (settings.soundEnabled && !audio_init())
    {
        settings.soundEnabled = false;
    }

    glfwSetErrorCallback(glfw_error_callback);

    if (!glfwInit())
    {
        audio_shutdown();
        std::cerr << "Failed to initialise GLFW.\n";
        return 1;
    }

    /**
     * Initialize the window and make sure that it stays on top and is focused once created
     */
    glfwWindowHint(GLFW_FOCUSED, GLFW_TRUE);
    glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(settings.windowWidth, settings.windowHeight, "Sorting Visualizer", nullptr, nullptr);
    if (window == nullptr)
    {
        glfwTerminate();
        audio_shutdown();
        std::cerr << "Failed to create a window.\n";
        return 1;
    }

    glfwSetWindowUserPointer(window, &settings);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwMakeContextCurrent(window);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, settings.windowWidth, 0, settings.windowHeight, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Vsync on: the loop used to spin a core flat out redrawing frames nobody sees
    glfwSwapInterval(1);

    // Initialize ImGui here for real-time performance statistics
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr; // Do not litter the working directory
    // Setup ImGui style
    ImGui::StyleColorsDark();
    // Setup Platform/Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(nullptr); // Let the backend pick a GLSL version that fits the context

    int comparisonCount  = 0;
    int arrayAccessCount = 0;

    int  sweepStep = 0;
    auto mode      = MODE::RANDOMIZING;

    KeyLatch enterKey, pKey, zKey, oneKey, escapeKey;

    auto   idleStart            = Clock::now();
    auto   lastFrame            = Clock::now();
    double stepAccumulator      = 0.0;
    double randomizeAccumulator = 0.0;

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        const auto   frameStart   = Clock::now();
        const double frameSeconds = std::min(std::chrono::duration<double>(frameStart - lastFrame).count(), 0.25);
        lastFrame                 = frameStart;

        const bool wantsSettings  = oneKey.pressed(window, GLFW_KEY_1);
        const bool wantsRandomize = zKey.pressed(window, GLFW_KEY_Z);
        const bool wantsStep      = enterKey.pressed(window, GLFW_KEY_ENTER);

        if (pKey.pressed(window, GLFW_KEY_P))
        {
            print_values(values);
        }

        if (escapeKey.pressed(window, GLFW_KEY_ESCAPE))
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        if (wantsSettings || wantsRandomize || wantsStep)
        {
            idleStart = frameStart;
        }

        if (wantsRandomize)
        {
            std::cout << "Randomizing...\n";
            comparisonCount  = 0;
            arrayAccessCount = 0;
            sweepStep        = 0;
            begin_new_sort();
            mode = MODE::RANDOMIZING;
        }
        else if (wantsSettings)
        {
            mode = MODE::SETTINGS;
        }

        // Blocks on the console; the window stays up but cannot be interacted with
        if (mode == MODE::SETTINGS)
        {
            sortingStep = read_settings(settings, values, minimumValue, maximumValue, true);

            if (console_input_closed() || !sortingStep)
            {
                break;
            }

            comparisonCount  = 0;
            arrayAccessCount = 0;
            sweepStep        = 0;
            idleStart        = Clock::now();
            lastFrame        = Clock::now();
            stepAccumulator  = 0.0;

            std::cout << "Randomizing...\n";
            mode = MODE::RANDOMIZING;
        }

        update_bar_positions(values, settings.windowWidth);

        const int toneDuration = settings.soundEnabled ? static_cast<int>(settings.delaySeconds * 1000.0f) : -1;

        // Work out how many algorithm steps this frame has earned
        int stepBudget = 0;
        if (settings.delaySeconds > 0.0f)
        {
            stepAccumulator += frameSeconds;
            while (stepAccumulator >= settings.delaySeconds && stepBudget < MAX_STEPS_PER_FRAME)
            {
                stepAccumulator -= settings.delaySeconds;
                stepBudget++;
            }
        }
        else
        {
            stepAccumulator = 0.0;
            stepBudget      = MAX_STEPS_PER_FRAME;
        }

        switch (mode)
        {
            case MODE::RANDOMIZING:
            {
                randomizeAccumulator += frameSeconds;

                const double perStep = values.empty() ? RANDOMIZE_SECONDS : RANDOMIZE_SECONDS / static_cast<double>(values.size());

                int swaps = 0;
                while (randomizeAccumulator >= perStep && swaps < MAX_STEPS_PER_FRAME)
                {
                    randomizeAccumulator -= perStep;
                    swaps++;

                    if (randomize_step(values, arrayAccessCount, comparisonCount, toneDuration))
                    {
                        refresh_value_range(values, minimumValue, maximumValue);

                        // The scramble does not count towards the sort's statistics
                        comparisonCount      = 0;
                        arrayAccessCount     = 0;
                        randomizeAccumulator = 0.0;

                        // Start the chosen algorithm on a clean slate
                        begin_new_sort();
                        mode = MODE::SORTING;
                        break;
                    }
                }

                break;
            }

            case MODE::SORTING:
            {
                if (settings.automatic)
                {
                    for (int i = 0; i < stepBudget; ++i)
                    {
                        if (sortingStep(values, arrayAccessCount, comparisonCount, toneDuration))
                        {
                            mode      = MODE::COMPLETED;
                            sweepStep = 0;
                            break;
                        }

                        if (std::chrono::duration<double>(Clock::now() - frameStart).count() > FRAME_STEP_BUDGET_SECONDS)
                        {
                            break;
                        }
                    }
                }
                else if (wantsStep) // Manual stepping, one comparison per Enter
                {
                    if (sortingStep(values, arrayAccessCount, comparisonCount, toneDuration))
                    {
                        mode      = MODE::COMPLETED;
                        sweepStep = 0;
                    }
                }

                break;
            }

            case MODE::IDLE:
            {
                if (std::chrono::duration_cast<std::chrono::seconds>(frameStart - idleStart).count() >= IDLE_SECONDS)
                {
                    std::cout << "\nIdle for " << IDLE_SECONDS << " seconds. Showing settings menu...\n";
                    mode = MODE::SETTINGS;
                }

                break;
            }

            case MODE::COMPLETED:
            case MODE::SETTINGS:
                break;
        }

        glClear(GL_COLOR_BUFFER_BIT);

        // Draw the bars
        const float barWidth = values.empty() ? 0.0f : static_cast<float>(settings.windowWidth) / static_cast<float>(values.size());

        draw_values(values, barWidth, static_cast<float>(settings.windowHeight), minimumValue, maximumValue, mode, sweepStep, toneDuration);

        // Advance the "finished" sweep only after it has been drawn
        if (mode == MODE::COMPLETED)
        {
            sweepStep++;

            if (sweepStep >= static_cast<int>(values.size()))
            {
                sweepStep = 0;
                mode      = MODE::IDLE;
                idleStart = Clock::now();
            }
        }

        // Draw the ImGui statistics
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.0f);
        ImGui::Begin("Statistics", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);

        if (const SortConfig* config = find_algorithm(settings.algorithm))
        {
            ImGui::Text("%s  (%s)", config->name, config->complexity);
        }

        ImGui::Text("Delay: %0.2f ms", settings.delaySeconds * 1000.0f);
        ImGui::Text("Comparisons: %d", comparisonCount);
        ImGui::Text("Array accesses: %d", arrayAccessCount);
        ImGui::Separator();
        ImGui::Text("1 settings | Z shuffle | P print | Esc quit");

        if (!settings.automatic)
        {
            ImGui::Text("Enter advances one step");
        }

        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Free all the memory
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    audio_shutdown();

    return 0;
}
