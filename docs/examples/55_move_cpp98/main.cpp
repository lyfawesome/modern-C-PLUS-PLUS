#include <iostream>
#include <string>
#include <vector>

struct Batch {
    std::vector<std::string> labels;
};

int main()
{
    Batch original;
    original.labels.push_back("north");
    original.labels.push_back("east");

    Batch copied = original;
    copied.labels.front() = "south";

    Batch moved;
    moved.labels.swap(original.labels);

    std::cout << copied.labels.front() << ' ' << moved.labels.front() << '\n';
    std::cout << "original empty=" << original.labels.empty() << '\n';
    original.labels.push_back("spare");
    std::cout << original.labels.front() << '\n';
}
