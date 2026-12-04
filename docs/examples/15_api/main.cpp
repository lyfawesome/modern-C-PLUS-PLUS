#include <chrono>
#include <iostream>

enum class Cabin { standard, quiet };

struct Booking {
    std::chrono::minutes duration;
    int passengers;
    Cabin cabin = Cabin::standard;
};

[[nodiscard]] bool print_booking(const Booking& request)
{
    if (request.passengers < 1 || request.passengers > 10
        || request.duration <= std::chrono::minutes{0}
        || (request.cabin != Cabin::standard && request.cabin != Cabin::quiet)) {
        return false;
    }
    std::cout << request.passengers << " passengers, " << request.duration.count()
              << " min, " << (request.cabin == Cabin::quiet ? "quiet" : "standard")
              << '\n';
    return true;
}

int main()
{
    using namespace std::chrono_literals;
    if (!print_booking({.duration = 45min, .passengers = 2, .cabin = Cabin::quiet})) {
        return 1;
    }
    if (!print_booking({.duration = 45min, .passengers = 0})) {
        std::cout << "rejected\n";
    }
}
