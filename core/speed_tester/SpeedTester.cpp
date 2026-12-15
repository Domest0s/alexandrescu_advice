#include "SpeedTester.hpp"

#include <cassert>
#include <cstring>
#include <vector>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <mutex>
#include <functional>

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


void draw_table(const std::vector<SpeedTester::SpeedTestResult>& results,
        bool redraw)
{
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
        std::cout << vt100::move_up(tableHeight);
    }

    // render table header
    std::cout << std::setw(maxTitleLen) << "N";
    for (const auto& run : results[0].runs)
    {
        std::cout << std::setw(TIME_WIDTH) << run.N;
    }
    std::cout << "\n";

    // render table body
    for (const SpeedTester::SpeedTestResult& result : results)
    {
        std::cout << std::setw(maxTitleLen) << result.name;

        for (const SpeedTester::SpeedTestResult::Run& run : result.runs)
        {
            std::cout << std::setw(TIME_WIDTH);
            switch (run.state)
            {
            case SpeedTester::SpeedTestResult::Run::State::NotStarted:
            {
                std::cout << '.';
                break;
            }
            case SpeedTester::SpeedTestResult::Run::State::Running:
            {
                std::cout << randChar('A', 'z');
                break;
            }
            case SpeedTester::SpeedTestResult::Run::State::Complete:
            {
                std::cout << run.elapsedUs;
                break;
            }
            default:
                assert(false && "invalid state");
            }
        }

        std::cout << "\n";
    }
}


SpeedTester::SpeedTester(const std::vector<SortDescriptor> &algorithms, size_t n_floor, size_t n_ceiling)
    : m_algorithms(algorithms)
    , m_nFloor(n_floor)
    , m_nCeiling(n_ceiling)
{}

void SpeedTester::run()
{
    std::vector<SpeedTestResult> results = allocateResutSlots(m_algorithms, m_nFloor, m_nCeiling);

    // prepare tasks
    std::vector<std::function<void(void)>> tasks;

    for (size_t i = 0; i < m_algorithms.size(); i++)
    {
        const SortDescriptor& algorithm = m_algorithms[i];
        SpeedTestResult& series = results[i];

        std::vector<SpeedTestResult::Run>& runs = series.runs;

        for (SpeedTestResult::Run& run : runs)
        {
            // NOTE (ask Buck): no mutex needed because results are committed to pre-allocated
            // indepedent memory slots. But will ever see the final data?

            tasks.push_back([&run, sort = algorithm.sorter]()
                {
                    // prerun
                    run.state = SpeedTestResult::Run::State::Running;

                    // Act
                    using namespace std::chrono;

                    // generate array of random numbers.
                    std::vector<int32_t> arr = generateRandomArray(run.N);
                    assert(arr.size() == run.N);

                    auto job = [&sort, &arr]() {
                        sort(arr.data(), arr.size());
                        };
                    run.elapsedUs = measure<std::chrono::microseconds>(job);

                    // post run
                    run.state = SpeedTestResult::Run::State::Complete;
                });
        }
    }

    std::vector<std::thread> workers;
    std::mutex ticket_pool_mutex;   // regulates access to the result table

    size_t no_workers = std::thread::hardware_concurrency();
    if (no_workers == 0)
    {
        no_workers = DEFAULT_WORKERS;
    }

    for (size_t i = 0; i < no_workers; i++)
    {
        workers.emplace_back(worker_routine, std::ref(tasks), &ticket_pool_mutex);
    }

    bool redraw = false;
    do
    {
        draw_table(results, redraw);
        redraw = true;

        using namespace std::chrono_literals;
        std::this_thread::sleep_for(100ms);
    } while (!isFinished(results, ticket_pool_mutex));
    draw_table(results, true);

    for (std::thread& t : workers)
    {
        t.join();
    }
}
