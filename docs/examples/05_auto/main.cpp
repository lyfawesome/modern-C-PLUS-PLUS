#include <iostream>
#include <type_traits>

struct Score {
    int points;
};

decltype(auto) points(Score& score)
{
    return (score.points);
}

int main()
{
    Score original{10};
    const Score& read_only = original;
    auto copy = read_only;
    auto& alias = original;
    const auto& observer = original;
    static_assert(std::is_same_v<decltype(copy), Score>);
    static_assert(std::is_same_v<decltype(alias), Score&>);
    static_assert(std::is_same_v<decltype(observer), const Score&>);
    static_assert(std::is_same_v<decltype(points(original)), int&>);

    auto copied_points = points(original);
    copied_points += 2;
    std::cout << "separate=" << copied_points << " original=" << original.points << '\n';
    auto& ref = points(original);
    ref += 2;
    points(original) += 2;
    std::cout << "after=" << original.points << '\n';

    copy.points = 11;
    alias.points = 15;
    std::cout << "copy=" << copy.points << " visible=" << observer.points << '\n';
}
