#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct Batch {
    std::vector<std::string> labels;
};

class Marker {
public:
    explicit Marker(int value) : value_{value} {}
    Marker(const Marker&) = delete;
    Marker(Marker&&) = delete;
    int value() const { return value_; }

private:
    int value_;
};

Marker make_marker()
{
    return Marker{42};
}

int main()
{
    Batch original{{"north", "east"}};
    Batch copied = original;
    copied.labels.front() = "south";

    Batch moved = std::move(original);
    original.labels = {"spare"};

    std::cout << copied.labels.front() << ' ' << moved.labels.front()
              << ' ' << original.labels.front() << '\n';
    std::cout << "marker=" << make_marker().value() << '\n';
}
