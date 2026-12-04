#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

int main(int argc, char* argv[])
{
    const std::filesystem::path file = argc > 1 ? argv[1] : "readings.txt";
    std::ifstream input{file, std::ios::binary};
    if (!input) {
        std::cerr << "cannot open input\n";
        return 2;
    }

    int total{};
    int rejected{};
    int lines{};
    std::string line;
    while (std::getline(input, line)) {
        if (++lines > 200 || line.size() > 32) {
            std::cerr << "input limit exceeded\n";
            return 4;
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        int value{};
        const auto* end = line.data() + line.size();
        const auto [next, ec] = std::from_chars(line.data(), end, value);
        if (ec != std::errc{} || next != end || value < 0 || value > 100
            || total > 10000 - value) {
            ++rejected;
        } else {
            total += value;
        }
    }
    if (input.bad() || !input.eof()) {
        std::cerr << "read failed\n";
        return 3;
    }
    std::cout << "total=" << total << " rejected=" << rejected << '\n';
}
