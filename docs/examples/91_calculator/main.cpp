#include <iostream>
#include <limits>
#include <optional>

struct Calculator {
    virtual std::optional<int> calculate(int a, int b) const = 0;
    virtual ~Calculator() = default;
};

struct Add final : Calculator {
    std::optional<int> calculate(int a, int b) const override
    {
        if ((b > 0 && a > std::numeric_limits<int>::max() - b) ||
            (b < 0 && a < std::numeric_limits<int>::min() - b)) {
            return std::nullopt;
        }
        return a + b;
    }
};

struct Divide final : Calculator {
    std::optional<int> calculate(int a, int b) const override
    {
        if (b == 0 || (a == std::numeric_limits<int>::min() && b == -1)) {
            return std::nullopt;
        }
        return a / b;
    }
};

const Calculator* getCalculator(char op)
{
    static const Add add;
    static const Divide divide;
    switch (op) {
    case '+': return &add;
    case '/': return &divide;
    default: return nullptr;
    }
}

void run(int a, char op, int b)
{
    const auto* calculator = getCalculator(op);
    if (!calculator) {
        std::cout << "unknown operator\n";
        return;
    }
    if (auto value = calculator->calculate(a, b)) {
        std::cout << *value << '\n';
    } else {
        std::cout << "invalid operands\n";
    }
}

int main()
{
    run(6, '+', 3);
    run(6, '/', 3);
    run(0, '/', 3);
    run(6, '/', 0);
    run(6, '?', 3);
}
