#include "trip.hpp"

#include <algorithm>
#include <charconv>
#include <ostream>
#include <system_error>

bool Trips::add(std::string_view row)
{
    const auto comma = row.find(',');
    if (comma == std::string_view::npos || comma == 0 || comma > 12) {
        return false;
    }
    const auto name = row.substr(0, comma);
    if (!std::ranges::all_of(name, [](char c) { return c >= 'a' && c <= 'z'; })) {
        return false;
    }
    const auto seats = row.substr(comma + 1);
    int value{};
    const auto end = seats.data() + seats.size();
    const auto [tail, error] = std::from_chars(seats.data(), end, value);
    if (error != std::errc{} || tail != end || value < 0 || value > 50) {
        return false;
    }
    return stops_.try_emplace(std::string{name}, value).second;
}

void Trips::print(std::ostream& output) const
{
    int total{};
    for (const auto& [name, seats] : stops_) {
        output << name << ": " << seats << '\n';
        total += seats;
    }
    output << "total: " << total << '\n';
}
