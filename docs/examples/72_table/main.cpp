#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <thread>

class Scores {
    std::map<std::string, int> table;
    std::mutex mutex;
public:
    void add(const std::string& name) {
        std::lock_guard lock{mutex};
        ++table[name];
    }

    int get(const std::string& name) {
        std::lock_guard lock{mutex};
        auto it = table.find(name);
        return it == table.end() ? 0 : it->second;
    }

    void erase(const std::string& name) {
        std::lock_guard lock{mutex};
        table.erase(name);
    }
};

int main()
{
    Scores scores;
    auto work = [&] {
        for (int i = 0; i < 100; ++i)
            scores.add("小彭老师");
    };
    std::jthread a{work};
    std::jthread b{work};
    a.join();
    b.join();
    int saved = scores.get("小彭老师");
    scores.erase("小彭老师");
    std::cout << saved << ' ' << scores.get("小彭老师") << '\n';
}
