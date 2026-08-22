cmake_minimum_required(VERSION 3.20)
project(VisualSorterProjectV2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

option(VISUAL_SORTER_WITH_AUDIO "Build with SDL3 audio support" ON)
option(VISUAL_SORTER_FETCH_DEPS "Download missing dependencies with FetchContent" ON)
option(VISUAL_SORTER_BUILD_TESTS "Build sorting correctness tests" ON)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

find_package(OpenGL REQUIRED)

find_package(glfw3 3.3 QUIET)
if (NOT glfw3_FOUND)
    if (NOT VISUAL_SORTER_FETCH_DEPS)
        message(FATAL_ERROR
                "GLFW was not found. Install or configure with -DVISUAL_SORTER_FETCH_DEPS=ON.")
    endif ()

    message(STATUS "GLFW not found on the system; fetching...")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(glfw
            GIT_REPOSITORY https://github.com/glfw/glfw.git
            GIT_TAG 3.4
            GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(glfw)
endif ()

if (VISUAL_SORTER_WITH_AUDIO)
    find_package(SDL3 QUIET)
    if (NOT SDL3_FOUND)
        if (NOT VISUAL_SORTER_FETCH_DEPS)
            message(WARNING "SDL3 was not found; building without audio.")
            set(VISUAL_SORTER_WITH_AUDIO OFF)
        else ()
            message(STATUS "SDL3 not found on the system; fetching...")
            set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
            set(SDL_SHARED ON CACHE BOOL "" FORCE)
            set(SDL_STATIC OFF CACHE BOOL "" FORCE)

            FetchContent_Declare(SDL3
                    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
                    GIT_TAG release-3.2.10
                    GIT_SHALLOW TRUE)
            FetchContent_MakeAvailable(SDL3)
        endif ()
    endif ()
endif ()

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/imgui")
if (NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    if (NOT VISUAL_SORTER_FETCH_DEPS)
        message(FATAL_ERROR "vendor/imgui is empty. Run 'git submodule update --init --recursive' or configure with -DVISUAL_SORTER_FETCH_DEPS=ON.")
    endif ()

    message(STATUS "vendor/imgui is empty; fetching ImGui...")
    FetchContent_Declare(imgui
            GIT_REPOSITORY https://github.com/ocornut/imgui.git
            GIT_TAG v1.91.8
            GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(imgui)
    set(IMGUI_DIR "${imgui_SOURCE_DIR}")
endif ()

add_library(imgui STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp")

target_include_directories(imgui PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

add_library(sorting STATIC
        src/Value.cpp
        src/sound.cpp
        src/sort_state.cpp
        algorithms/bogo_sort.cpp
        algorithms/bubble_sort.cpp
        algorithms/cocktail_sort.cpp
        algorithms/gnome_sort.cpp
        algorithms/heap_sort.cpp
        algorithms/insertion_sort.cpp
        algorithms/quicksort_ipv.cpp
        algorithms/radix_lsd_bucket_sort.cpp
        algorithms/randomize.cpp
        algorithms/selection_sort.cpp
        algorithms/shell_sort.cpp
        algorithms/spreadsort.cpp
        algorithms/timsort.cpp)

target_include_directories(sorting PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/algorithms")

if (VISUAL_SORTER_WITH_AUDIO)
    target_compile_definitions(sorting PUBLIC VISUAL_SORTER_WITH_AUDIO)
    target_link_libraries(sorting PUBLIC SDL3::SDL3)
endif ()

if (MSVC)
    target_compile_options(sorting PRIVATE /W4)
else ()
    target_compile_options(sorting PRIVATE -Wall -Wextra)
endif ()

add_executable(VisualSorterProjectV2
        main.cpp
        src/logic.cpp
        src/benchmark.cpp)

target_link_libraries(VisualSorterProjectV2 PRIVATE sorting imgui glfw OpenGL::GL)

if (MSVC)
    target_compile_options(VisualSorterProjectV2 PRIVATE /W4)
else ()
    target_compile_options(VisualSorterProjectV2 PRIVATE -Wall -Wextra)
endif ()

if (WIN32)
    add_custom_command(TARGET VisualSorterProjectV2 POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:VisualSorterProjectV2> $<TARGET_FILE_DIR:VisualSorterProjectV2>
            COMMAND_EXPAND_LISTS)
endif ()

if (VISUAL_SORTER_BUILD_TESTS)
    enable_testing()

    add_executable(sorting_tests tests/sorting_tests.cpp)
    target_link_libraries(sorting_tests PRIVATE sorting)

    if (MSVC)
        target_compile_options(sorting_tests PRIVATE /W4)
    else ()
        target_compile_options(sorting_tests PRIVATE -Wall -Wextra)
    endif ()

    add_test(NAME sorting_tests COMMAND sorting_tests)
endif ()
