#include <coroutine>
#include <exception>
#include <iostream>
#include <optional>
#include <utility>

class Steps {
public:
    struct promise_type {
        int current{};

        Steps get_return_object() noexcept
        {
            return Steps{Handle::from_promise(*this)};
        }

        std::suspend_always initial_suspend() const noexcept { return {}; }
        std::suspend_always final_suspend() const noexcept { return {}; }

        std::suspend_always yield_value(int value) noexcept
        {
            current = value;
            return {};
        }

        void return_void() const noexcept {}
        void unhandled_exception() const noexcept { std::terminate(); }
    };

    Steps(const Steps&) = delete;
    Steps(Steps&& other) noexcept : handle_{std::exchange(other.handle_, {})} {}
    ~Steps() { if (handle_) { handle_.destroy(); } }

    std::optional<int> next()
    {
        if (!handle_ || handle_.done()) {
            return std::nullopt;
        }
        handle_.resume();
        if (handle_.done()) {
            return std::nullopt;
        }
        return handle_.promise().current;
    }

private:
    using Handle = std::coroutine_handle<promise_type>;
    explicit Steps(Handle handle) : handle_{handle} {}
    Handle handle_;
};

Steps checkpoints(int first)
{
    co_yield first;
    co_yield first + 2;
    co_return;
}

int main()
{
    auto steps = checkpoints(5);
    while (const auto value = steps.next()) {
        std::cout << *value << '\n';
    }
    std::cout << "done\n";
}
