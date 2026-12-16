#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

class SpeedTester
{
public:

    /**
     * @brief holds the pointer to the sorting function and its human-readable name
     */
    struct SortDescriptor
    {
        // This will be our API - all sort functions should acceept two arguments:
        //  1) pointer to a 32 bit signed integer
        //  2) and length of the array a size_t value.
        typedef void (*Sorter)(int32_t* arr, size_t size);

        Sorter sorter;
        const char* name;
    };

    struct SpeedTestResult
    {
        struct Run
        {
            enum class State
            {
                NotStarted,
                Running,
                Complete
            };

            explicit Run(size_t N_in)
                : N(N_in)
                , elapsedUs(0)
                , state(State::NotStarted)
            {}

            size_t N;
            uint64_t elapsedUs;
            State state;
        };

        const char* name = nullptr;
        std::vector<Run> runs;
    };

private:
    std::vector<SortDescriptor> m_algorithms;
    size_t m_nFloor;
    size_t m_nCeiling;

public:
    SpeedTester(const std::vector<SortDescriptor> &algorithms, size_t n_floor, size_t n_ceiling);

    void run();
};

