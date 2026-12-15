#include <array>
#include <generator>
#include <iostream>

struct Trace {
    ~Trace() { std::cout << "close\n"; }
};

std::generator<int> hits(std::array<int, 5> pages)
{
    Trace file;
    for (int page : pages) {
        std::cout << "read " << page << '\n';
        if (page % 2 != 0) {
            co_yield page;
        }
    }
    std::cout << "end of file\n";
}

int main()
{
    {
        auto results = hits({4, 5, 6, 7, 8});
        std::cout << "ready\n";
        for (int page : results) {
            std::cout << "found " << page << '\n';
            break;
        }
        std::cout << "out of loop\n";
    }
    std::cout << "out of scope\n";
}
