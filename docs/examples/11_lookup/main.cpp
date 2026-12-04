#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>

int main()
{
    const std::string_view stops[]{"oak", "river", "oak"};
    std::map<std::string_view, int> ordered;
    std::unordered_map<std::string_view, int> hashed;

    for (const auto stop : stops) {
        ++ordered[stop];
        ++hashed[stop];
    }
    for (const auto& [name, count] : ordered) {
        std::cout << name << '=' << count << '\n';
    }
    const auto found = hashed.find("ocean");
    std::cout << "ocean_found=" << (found != hashed.end()) << " keys=" << hashed.size() << '\n';
}
