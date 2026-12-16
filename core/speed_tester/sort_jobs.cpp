#include "sort_jobs.hpp"

#include <cassert>


void worker_routine(std::vector<std::function<void(void)>>& tasks, std::mutex* ticket_pool_mutex)
{
    assert(ticket_pool_mutex != nullptr && "Mutex pointer cannot be null");

    while (true)
    {
        std::function<void(void)> task;
        {
            std::lock_guard<std::mutex> guard(*ticket_pool_mutex);

            if (tasks.empty())
            {
                // no more tasks to process - exit the thread
                return;
            }
            else
            {
                task = tasks.back();
                tasks.pop_back();
            }
        }

        task();
    }
}
