#include <array>
#include <cstddef>
#include <iostream>
#include <mdspan>

int main()
{
    std::array storage{1, 2, 3, 4, 5, 6};
    using Shape = std::extents<std::size_t, 2, 3>;
    std::mdspan<int, Shape> row_major{storage.data()};
    std::mdspan<int, Shape, std::layout_left> column_major{storage.data()};

    std::cout << row_major[1, 0] << ' ' << column_major[1, 0] << '\n';
    row_major[1, 0] = 40;
    std::cout << storage[3] << '\n';
}
