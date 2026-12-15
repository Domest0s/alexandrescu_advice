#pragma once

#include <functional>
#include <vector>
#include <mutex>

/**
 * @desc worker thread routine - pops a task from the queue and executes it
 */
void worker_routine(std::vector<std::function<void(void)>>& tasks, std::mutex* ticket_pool_mutex);
