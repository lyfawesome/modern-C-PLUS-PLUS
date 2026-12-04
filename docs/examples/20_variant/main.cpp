#include <iostream>
#include <string_view>
#include <variant>

struct Arrive { int platform; };
struct Delay { int minutes; };

struct Describe {
    void operator()(Arrive event) const
    {
        std::cout << "arrive at " << event.platform << '\n';
    }
    void operator()(Delay event) const
    {
        std::cout << "delay " << event.minutes << " min\n";
    }
};

int main()
{
    using Notice = std::variant<Arrive, Delay>;
    Notice notice = Arrive{2};
    std::visit(Describe{}, notice);
    notice = Delay{5};
    std::visit(Describe{}, notice);
}
