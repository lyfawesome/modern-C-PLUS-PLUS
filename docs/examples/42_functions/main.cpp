#include <iostream>

template<class T>
T square(T x) { return x * x; }

int main(int argc, char* argv[])
{
    std::cout << square(7) << ' ' << square(1.5) << '\n';
    if (argc > 1) {
        std::cout << argv[1] << '\n';
    }
}
