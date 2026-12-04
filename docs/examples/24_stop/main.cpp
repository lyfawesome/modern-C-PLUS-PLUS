#include <condition_variable>
#include <future>
#include <iostream>
#include <mutex>
#include <stop_token>
#include <thread>

int main()
{
    std::mutex mutex;
    std::condition_variable_any changed;
    std::promise<bool> result;
    auto finished = result.get_future();

    std::jthread worker([&](std::stop_token stop) {
        std::unique_lock lock{mutex};
        const bool ready = changed.wait(lock, stop, [] { return false; });
        result.set_value(ready);
    });

    worker.request_stop();
    std::cout << "task ready=" << finished.get() << '\n';
}
