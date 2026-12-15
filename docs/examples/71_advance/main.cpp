#include <forward_list>
#include <iostream>
#include <iterator>
#include <list>
#include <stdexcept>
#include <vector>

template<std::forward_iterator It>
void step(It& it, std::iter_difference_t<It> n)
{
    if constexpr (std::random_access_iterator<It>) {
        it += n;
    } else {
        if constexpr (std::bidirectional_iterator<It>) {
            while (n < 0) {
                --it;
                ++n;
            }
        } else if (n < 0) {
            throw std::invalid_argument("forward only");
        }
        while (n > 0) {
            ++it;
            --n;
        }
    }
}

int main()
{
    std::list<int> a{10, 20, 30};
    auto i = a.begin();
    step(i, 2);
    std::cout << *i << ' ';
    step(i, -1);
    std::cout << *i << '\n';

    std::vector<int> b{10, 20, 30};
    auto j = b.begin();
    step(j, 2);
    std::cout << *j << '\n';

    std::forward_list<int> c{10, 20, 30};
    auto k = c.begin();
    step(k, 2);
    std::cout << *k << '\n';
    try {
        step(k, -1);
    } catch (const std::invalid_argument& e) {
        std::cout << e.what() << '\n';
    }
}
