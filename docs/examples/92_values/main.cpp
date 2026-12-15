#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>

struct Film {
    Film() = default;
    Film(const Film&) { std::cout << "copy\n"; }
    Film(Film&&) noexcept { std::cout << "move\n"; }
};

struct Camera { Film film; };

struct AnotherCamera {
    Film film;
    ~AnotherCamera() = default;
};

struct Album { std::vector<int> photos; };

int main()
{
    Camera a;
    Camera b{std::move(a)};
    AnotherCamera c;
    AnotherCamera d{std::move(c)};
    static_assert(std::is_move_constructible_v<AnotherCamera>);
    (void)b;
    (void)d;
    Album yours{{1, 2}};
    Album mine = yours;
    mine.photos[0] = 9;
    std::cout << yours.photos[0] << ' ' << mine.photos[0] << '\n';
}
