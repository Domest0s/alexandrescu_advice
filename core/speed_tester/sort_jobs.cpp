#include "sort_jobs.hpp"


void worker_routine(std::vector<std::function<void(void)>>& tasks, std::mutex* ticket_pool_mutex)
{
    while (true)
    {
        std::function<void(void)> task;
        {
            std::lock_guard<std::mutex> guard(*ticket_pool_mutex);

            if (tasks.empty())
            {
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
