#include <array>
#include <cstdint>
#include <iostream>

struct Cart {
    int speed;
    std::uint64_t barcode;
};

struct Columns {
    std::array<int, 3> speeds;
    std::array<std::uint64_t, 3> barcodes;
};

template<class Rows>
int count_fast_rows(const Rows& carts, int threshold)
{
    int result{};
    for (const auto& cart : carts) {
        result += cart.speed > threshold;
    }
    return result;
}

template<class Speeds>
int count_fast_columns(const Speeds& speeds, int threshold)
{
    int result{};
    for (const int speed : speeds) {
        result += speed > threshold;
    }
    return result;
}

int main()
{
    const std::array rows{Cart{10, 8001}, Cart{26, 8002}, Cart{19, 8003}};
    const Columns columns{{10, 26, 19}, {8001, 8002, 8003}};
    std::cout << count_fast_rows(rows, 15) << ' '
              << count_fast_columns(columns.speeds, 15) << '\n';
}
