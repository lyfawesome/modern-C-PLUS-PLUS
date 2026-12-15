#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <unordered_map>
#include <vector>

class Cache {
    std::size_t limit;
    std::unordered_map<int, int> values;
    std::vector<int> order;

    void touch(int key)
    {
        auto it = std::find(order.begin(), order.end(), key);
        std::rotate(it, it + 1, order.end());
    }

public:
    explicit Cache(std::size_t capacity) : limit(capacity)
    {
        order.reserve(limit);
    }

    void put(int key, int value)
    {
        if (!limit) {
            return;
        }
        if (!values.insert_or_assign(key, value).second) {
            touch(key);
            return;
        }
        if (order.size() == limit) {
            values.erase(order.front());
            order.erase(order.begin());
        }
        order.push_back(key);
    }

    std::optional<int> get(int key)
    {
        auto it = values.find(key);
        if (it == values.end()) {
            return std::nullopt;
        }
        touch(key);
        return it->second;
    }
};

int main()
{
    Cache c(2);
    c.put(1, 42);
    c.put(2, 43);
    std::cout << c.get(1).value() << '\n';
    c.put(3, 99);
    std::cout << c.get(1).has_value() << ' ' << c.get(2).has_value() << '\n';
    c.put(1, 100);
    std::cout << c.get(1).value() << '\n';
}
