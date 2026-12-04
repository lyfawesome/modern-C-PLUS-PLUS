#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>

int main()
{
    std::mutex mutex;
    std::condition_variable_any changed;
    std::queue<int> jobs;
    bool closed = false;
    int total{};

    std::jthread worker([&](std::stop_token stop) {
        for (;;) {
            std::unique_lock lock{mutex};
            const bool ready = changed.wait(lock, stop, [&] { return closed || !jobs.empty(); });
            if (!ready || jobs.empty()) {
                return;
            }
            const int next = jobs.front();
            jobs.pop();
            lock.unlock();
            total += next;
        }
    });

    {
        const std::lock_guard lock{mutex};
        jobs.push(4);
        jobs.push(7);
        closed = true;
    }
    changed.notify_one();
    worker.join();
    std::cout << "total=" << total << '\n';
}
