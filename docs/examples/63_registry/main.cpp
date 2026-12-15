#include <charconv>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>

struct Student {
    std::string name;
    int score;
};

using Field = std::variant<int, std::string>;
using Getter = std::function<Field(Student const &)>;
using Rule = std::function<bool(Student const &)>;

const std::map<std::string, Getter, std::less<>> fields{
    {"name", [](Student const &s) { return s.name; }},
    {"score", [](Student const &s) { return s.score; }},
};

Rule compile(std::string_view source)
{
    std::cout << "compile " << source << '\n';
    if (!source.starts_with("score>=")) {
        throw std::invalid_argument("bad field or operator");
    }
    source.remove_prefix(7);
    int n{};
    auto end = source.data() + source.size();
    auto [p, ec] = std::from_chars(source.data(), end, n);
    if (ec != std::errc{} || p != end || n < 0 || n > 100) {
        throw std::invalid_argument("bad score");
    }
    return [n](Student const &s) { return s.score >= n; };
}

int main()
{
    Student student{"Ming", 59};
    std::string query = "score>=60";
    std::string_view key{query.data(), 5};
    if (auto it = fields.find(key); it != fields.end()) {
        std::visit([](auto const &v) { std::cout << v << '\n'; }, it->second(student));
    }

    std::map<std::string, Rule, std::less<>> cache;
    auto match = [&](std::string_view source) {
        auto it = cache.find(source);
        if (it == cache.end()) {
            auto rule = compile(source);
            it = cache.try_emplace(std::string(source), std::move(rule)).first;
        }
        return it->second(student);
    };
    for (auto const &source : {query, query, std::string{"score>=60?"}}) {
        try {
            bool yes = match(source);
            std::cout << student.score << " -> " << yes << '\n';
        } catch (std::invalid_argument const &e) {
            std::cout << e.what() << '\n';
        }
        student.score = 60;
    }
    std::cout << "rules " << cache.size() << '\n';
}
