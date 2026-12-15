#include <cstddef>
#include <cstdint>
#include <iostream>

struct Point2 {
    double x;
    int y;
};

struct Marked {
    char visible;
    double x;
    int y;
};

struct Reordered {
    double x;
    int y;
    char visible;
};

int main()
{
    Point2 points[2]{};
    std::cout << "offsets " << offsetof(Point2, x) << ' ' << offsetof(Point2, y) << '\n';
    std::cout << "alignment " << alignof(Point2) << '\n';
    std::cout << "sizes " << sizeof(Point2) << ' ' << sizeof(points) << '\n';
    const auto first = reinterpret_cast<std::uintptr_t>(&points[0]);
    const auto second = reinterpret_cast<std::uintptr_t>(&points[1]);
    std::cout << "stride " << second - first << '\n';
    std::cout << "marked " << sizeof(Marked) << " reordered " << sizeof(Reordered) << '\n';
}
