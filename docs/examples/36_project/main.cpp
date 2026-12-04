#include "trip.hpp"

#include <fstream>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[])
{
    if (argc > 2) {
        std::cerr << "usage: 36_project [input-file]\n";
        return 2;
    }
    const char* path = argc == 2 ? argv[1] : "trips.txt";
    std::ifstream input{path, std::ios::binary};
    if (!input) {
        std::cerr << "cannot open input\n";
        return 2;
    }

    Trips trips;
    char buffer[65]{};
    std::size_t line{};
    while (input.getline(buffer, sizeof buffer)) {
        ++line;
        const auto extracted = static_cast<std::size_t>(input.gcount());
        const auto size = extracted - (input.eof() ? 0 : 1);
        std::string_view row{buffer, size};
        if (!row.empty() && row.back() == '\r') {
            row.remove_suffix(1);
        }
        if (line > 200 || !trips.add(row)) {
            std::cerr << "invalid record on line " << line << '\n';
            return 3;
        }
    }
    if (input.bad() || !input.eof()) {
        std::cerr << "could not read complete record\n";
        return 3;
    }
    trips.print(std::cout);
}
