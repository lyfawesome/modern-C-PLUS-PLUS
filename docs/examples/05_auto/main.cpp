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

    copy.points = 11;
    alias.points = 13;
    points(original) += 2;
    std::cout << "copy=" << copy.points << " visible=" << observer.points << '\n';
}
