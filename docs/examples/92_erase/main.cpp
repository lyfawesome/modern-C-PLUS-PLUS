#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>

bool failed(int score) { return score < 60; }

void print(const std::vector<int>& scores)
{
    for (int score : scores)
        std::cout << ' ' << score;
    std::cout << '\n';
}

int main()
{
    const std::vector<int> scores{80, 58, 59, 90};
    auto a = scores;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (failed(a[i]))
            a.erase(a.begin() + i);
    std::cout << "index";
    print(a);

    auto b = scores;
    for (auto it = b.begin(); it != b.end(); ) {
        if (failed(*it))
            it = b.erase(it);
        else
            ++it;
    }
    std::cout << "loop";
    print(b);

    auto c = scores;
    auto last = std::remove_if(c.begin(), c.end(), failed);
    std::cout << "size " << c.size() << " kept " << last - c.begin() << '\n';
    c.erase(last, c.end());
    std::cout << "erase";
    print(c);

    auto d = scores;
    auto count = std::erase_if(d, failed);
    std::cout << "removed " << count;
    print(d);
}
