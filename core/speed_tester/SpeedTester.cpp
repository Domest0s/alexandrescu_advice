#include "SpeedTester.hpp"

#include <cassert>
#include <cstring>
#include <array>
#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "vt100.hpp"
#include "rnum_generator/generator.h"
#include "sort_jobs.hpp"

/**
 * @desc runs the functor and retuns elapsed time in misroseconds [us]
 */
template<typename TUnit = std::chrono::microseconds, typename F>
uint64_t measure(F functor)
{
    using namespace std::chrono;
    uint64_t start = duration_cast<TUnit>
        (steady_clock::now().time_since_epoch()).count();

    functor();

    uint64_t end = duration_cast<TUnit>
        (steady_clock::now().time_since_epoch()).count();

    return end - start;
}




std::vector<SpeedTester::SpeedTestResult> allocateResutSlots(
        const std::vector<SpeedTester::SortDescriptor>& descriptors,
        const size_t min,
        const size_t max)
{
    std::vector<SpeedTester::SpeedTestResult> resultSlots;

    for (const SpeedTester::SortDescriptor& alg : descriptors)
    {
        resultSlots.push_back({ alg.name,{} });
        std::vector<SpeedTester::SpeedTestResult::Run>& runs = resultSlots.back().runs;

        for (size_t n = min; n <= max; n *= 10)
        {
            runs.emplace_back(n);
        }
    }

    return resultSlots;
}


bool isFinished(const std::vector<SpeedTester::SpeedTestResult>& resultTable,
        std::mutex& resultsAccessMutex)
{
    bool workComplete = true;
    std::lock_guard<std::mutex> guard(resultsAccessMutex);

    for (const SpeedTester::SpeedTestResult& result : resultTable)
    {
        for (const SpeedTester::SpeedTestResult::Run& run : result.runs)
        {
            workComplete &= run.state == SpeedTester::SpeedTestResult::Run::State::Complete;
        }
    }

    return workComplete;
}


char randChar(char low, char high) {
    return low + rand() % (high - low + 1);
}

std::string compactNumber(size_t n)
{
    if (n < 1000)
    {
        return std::to_string(n);
    }
    else if (n < 1'000'000)
    {
        return std::to_string(n / 1'000) + "K";
    }
    else
    {
        return std::to_string(n / 1'000'000) + "M";
    }
}

/**
 * @brief formats value into a fixed 3 character array:
 *        one decimal below 10 ("1.4"), a dot-padded integer below 100 ("11."),
 *        a plain integer below 1000 ("123"). Truncates, never rounds up
 *        into a 4th character.
 * @return 3 chars + '\0' array.
 */
std::array<char, 4> format3(double value)
{
    std::array<char, 4> out = { 0 };

    if (value < 9.95)
    {
        snprintf(out.data(), out.size(), "%.1f", value);
    }
    else if (value < 100)
    {
        snprintf(out.data(), out.size(), "%2d.", static_cast<int>(value));
    }
    else
    {
        assert(value < 1000 && "value must be less than 1000");
        snprintf(out.data(), out.size(), "%3d", static_cast<int>(value));
    }

    return out;
}

/**
 * @brief converts microseconds to a fixed 6 characters string representation
 *        of time: 3-char numeric part + unit ("1.0 us", "11. ms", "123 ms",
 *        "1.4 s ", "123 s "). Seconds may use a 4th digit ("1234 s");
 *        values beyond 9999 s clamp to "0000 s".
 */
std::string compactTime(uint64_t us)
{
    char buffer[8] = { 0 };

    if (us < 1'000)
    {
        std::array<char, 4> numeric = format3(static_cast<double>(us));
        snprintf(buffer, sizeof(buffer), "%s us", numeric.data());
        return std::string(buffer);
    }
    else if (us < 1'000'000)
    {
        double ms = static_cast<double>(us) / 1'000;
        std::array<char, 4> numeric = format3(ms);
        snprintf(buffer, sizeof(buffer), "%s ms", numeric.data());
        return std::string(buffer);
    }
    else
    {
        const double s = static_cast<double>(us) / 1'000'000;

        if (s < 1'000)
        {
            std::array<char, 4> numeric = format3(s);
            snprintf(buffer, sizeof(buffer), "%s s ", numeric.data());
            return std::string(buffer);
        }
        else if (s < 10'000)
        {
            // 4-digit seconds do not fit the fixed 3 char numeric part,
            // but "NNNN s" is already exactly 6 characters
            snprintf(buffer, sizeof(buffer), "%d s", static_cast<int>(s));
        }
        else // s >= 10'000
        {
            return "0000 s";
        }
    }

    return std::string(buffer);
}


std::string build_table(const std::vector<SpeedTester::SpeedTestResult>& results,
        bool redraw)
{
    std::stringstream ss;

    constexpr size_t TIME_WIDTH = 13;   // Width for printing time

    // for better formating, figure out the text width
    size_t maxTitleLen = 0;
    for (const SpeedTester::SpeedTestResult& desc : results)
    {
        if (strlen(desc.name) > maxTitleLen)
        {
            maxTitleLen = strlen(desc.name);
        }
    }

    if (redraw)
    {
        // 0. move cursor to the begginning of the table, so that we (!) redraw the table
        const size_t tableHeight = results.size() + 1;
        ss << vt100::move_up(tableHeight);
    }

    // render table header
    ss << std::setw(maxTitleLen) << "N";
    for (const SpeedTester::SpeedTestResult::Run& run : results[0].runs)
    {
        ss << std::setw(TIME_WIDTH) << compactNumber(run.N);
    }
    ss << "\n";

    // render table body
    for (const SpeedTester::SpeedTestResult& result : results)
    {
        ss << std::setw(maxTitleLen) << result.name;

        for (const SpeedTester::SpeedTestResult::Run& run : result.runs)
        {
            ss << std::setw(TIME_WIDTH);
            switch (run.state)
            {
            case SpeedTester::SpeedTestResult::Run::State::NotStarted:
            {
                ss << '.';
                break;
            }
            case SpeedTester::SpeedTestResult::Run::State::Running:
            {
                ss << randChar('A', 'z');
                break;
            }
            case SpeedTester::SpeedTestResult::Run::State::Complete:
            {
                ss << compactTime(run.elapsedUs);
                break;
            }
            default:
                assert(false && "invalid state");
            }
        }

        ss << "\n";
    }

    return ss.str();
}


SpeedTester::SpeedTester(const std::vector<SortDescriptor> &algorithms, size_t n_floor, size_t n_ceiling)
    : m_algorithms(algorithms)
    , m_nFloor(n_floor)
    , m_nCeiling(n_ceiling)
{}


static std::vector<std::function<void(void)>> createSortingTasks(
        const std::vector<SpeedTester::SortDescriptor>& algorithms,
        std::vector<SpeedTester::SpeedTestResult>* resultTable)
{
    assert(resultTable != nullptr && "Result table cannot be null");

    std::vector<std::function<void(void)>> tasks;

    for (size_t i = 0; i < algorithms.size(); i++)
    {
        const SpeedTester::SortDescriptor& algorithm = algorithms[i];
        SpeedTester::SpeedTestResult& series = resultTable->at(i);

        std::vector<SpeedTester::SpeedTestResult::Run>& runs = series.runs;

        for (SpeedTester::SpeedTestResult::Run& runResultSlot : runs)
        {
            tasks.push_back([&runResultSlot, sorter = algorithm.sorter]()
                {
                    // prerun
                    runResultSlot.state = SpeedTester::SpeedTestResult::Run::State::Running;

                    // Act
                    // generate array of random numbers.
                    std::vector<int32_t> arr = generateRandomArray(runResultSlot.N);
                    assert(arr.size() == runResultSlot.N);

                    auto job = [&sorter, &arr]() {
                        sorter(arr.data(), arr.size());
                        };
                    runResultSlot.elapsedUs = measure<std::chrono::microseconds>(job);

                    // post run
                    runResultSlot.state = SpeedTester::SpeedTestResult::Run::State::Complete;
                });
        }

    }

    return tasks;
}

void SpeedTester::run()
{
    std::vector<SpeedTestResult> results = allocateResutSlots(m_algorithms, m_nFloor, m_nCeiling);

    // prepare tasks
    std::vector<std::function<void(void)>> tasks = createSortingTasks(m_algorithms, &results);

    std::vector<std::thread> workers;
    std::mutex ticket_pool_mutex;   // regulates access to the result table

    // Number of worker threads
    size_t no_workers = std::thread::hardware_concurrency();
    if (no_workers == 0)
    {
        constexpr size_t DEFAULT_WORKERS = 4;
        no_workers = DEFAULT_WORKERS;
    }

    for (size_t i = 0; i < no_workers; i++)
    {
        workers.emplace_back(worker_routine, std::ref(tasks), &ticket_pool_mutex);
    }

    {
        const std::string table = build_table(results, false /* redraw */);
        std::cout << table;
        //render_table(table);
    }

    while (true)
    {
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(100ms);

        if (isFinished(results, ticket_pool_mutex))
        {
            //render_table(table);
            const std::string table = build_table(results, true /* redraw */);
            std::cout << table;
            break;
        }
        else
        {
            const std::string table = build_table(results, true /* redraw */);
            std::cout << table;
        }
    }

    for (std::thread& t : workers)
    {
        t.join();
    }
}
