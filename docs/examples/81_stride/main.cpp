#include <array>
#include <cstddef>
#include <iostream>
#include <mdspan>

template<class Image>
void show(Image image)
{
    for (std::size_t y = 0; y < image.extent(0); ++y) {
        for (std::size_t x = 0; x < image.extent(1); ++x) {
            std::cout << image[y, x] << (x + 1 == image.extent(1) ? '\n' : ' ');
        }
    }
}

int main()
{
    std::array pixels{1, 2, 3, 4, 5, 6};
    using Shape = std::extents<std::size_t, 2, 2>;
    auto start = pixels.data() + 1;
    std::mdspan<int, Shape> wrong{start};
    show(wrong);

    using Map = std::layout_stride::mapping<Shape>;
    Map map{Shape{}, std::array<std::size_t, 2>{3, 1}};
    std::mdspan<int, Shape, std::layout_stride> crop{start, map};
    show(crop);
    std::cout << "size=" << crop.size()
              << " span=" << map.required_span_size() << '\n';
    crop[1, 0] = 50;
    std::cout << "pixels[4]=" << pixels[4] << '\n';
}
