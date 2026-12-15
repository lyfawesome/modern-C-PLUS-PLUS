#include <iostream>
#include <limits>
#include <optional>
#include <string_view>

using Range = std::numeric_limits<int>;
static_assert(Range::digits <= 31);

std::optional<int> checked(long long value)
{
    if (value < Range::min() || value > Range::max())
        return std::nullopt;
    return static_cast<int>(value);
}

struct Calculator {
    virtual std::optional<int> calculate(int a, int b) const = 0;
    virtual ~Calculator() = default;
};

struct Add final : Calculator {
    std::optional<int> calculate(int a, int b) const override
    {
        return checked(static_cast<long long>(a) + b);
    }
};

struct Subtract final : Calculator {
    std::optional<int> calculate(int a, int b) const override
    {
        return checked(static_cast<long long>(a) - b);
    }
};

struct Multiply final : Calculator {
    std::optional<int> calculate(int a, int b) const override
    {
        return checked(static_cast<long long>(a) * b);
    }
};

struct Divide final : Calculator {
    std::optional<int> calculate(int a, int b) const override
    {
        if (b == 0) return std::nullopt;
        return checked(static_cast<long long>(a) / b);
    }
};

const Calculator* getCalculator(char op)
{
    static const Add add;
    static const Subtract subtract;
    static const Multiply multiply;
    static const Divide divide;
    switch (op) {
    case '+': return &add;
    case '-': return &subtract;
    case '*': return &multiply;
    case '/': return &divide;
    default:  return nullptr;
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

int main(int argc, char* argv[])
{
    if (argc == 2 && std::string_view{argv[1]} == "--input") {
        int a, b;
        char op;
        if (!(std::cin >> a >> b >> op)) {
            std::cerr << "expected two integers and an operator\n";
            return 1;
        }
        run(a, op, b);
        return 0;
    }
    run(6, '+', 3);
    run(6, '-', 3);
    run(6, '*', 3);
    run(6, '/', 3);
    run(0, '/', 3);
    run(6, '/', 0);
    run(6, '?', 3);
    run(Range::max(), '+', 1);
    run(Range::min(), '-', 1);
    run(Range::max(), '*', 2);
    run(Range::min(), '/', -1);
}
