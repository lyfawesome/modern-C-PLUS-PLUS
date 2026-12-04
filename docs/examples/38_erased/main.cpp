#include <functional>
#include <iostream>
#include <memory>
#include <utility>

class Rule {
    struct Interface {
        virtual ~Interface() = default;
        virtual int apply(int value) = 0;
    };

    template<class F>
    struct Model final : Interface {
        explicit Model(F callable) : callable_{std::move(callable)} {}
        int apply(int value) override { return callable_(value); }
        F callable_;
    };

public:
    template<class F>
    explicit Rule(F callable)
        : implementation_{std::make_unique<Model<F>>(std::move(callable))} {}

    int operator()(int value)
    {
        if (!implementation_) {
            throw std::bad_function_call{};
        }
        return implementation_->apply(value);
    }

private:
    std::unique_ptr<Interface> implementation_;
};

int main()
{
    Rule fixed{[](int value) { return value * 2; }};
    Rule owning{[bonus = std::make_unique<int>(3)](int value) { return value + *bonus; }};
    Rule next{std::move(owning)};
    std::cout << fixed(5) << ' ' << next(5) << '\n';
}
