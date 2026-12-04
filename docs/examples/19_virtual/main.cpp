#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

struct Banner {
    virtual ~Banner() = default;
    virtual std::string_view text() const = 0;
};

struct Welcome final : Banner {
    std::string_view text() const override { return "welcome"; }
};

struct Closed final : Banner {
    std::string_view text() const override { return "closed"; }
};

void display(const Banner& banner)
{
    std::cout << banner.text() << '\n';
}

int main()
{
    std::vector<std::unique_ptr<Banner>> signs;
    signs.push_back(std::make_unique<Welcome>());
    signs.push_back(std::make_unique<Closed>());
    for (const auto& sign : signs) {
        display(*sign);
    }
}
