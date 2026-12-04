#include "fare_c.h"

#include <iostream>

int main()
{
    int cents{};
    const int first = fare_cents(3, &cents);
    std::cout << first << ' ' << cents << '\n';
    const int second = fare_cents(-1, &cents);
    std::cout << second << ' ' << cents << '\n';
}
