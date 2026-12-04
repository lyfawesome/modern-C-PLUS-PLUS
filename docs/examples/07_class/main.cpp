#include <iostream>
#include <stdexcept>

class SeatPool {
public:
    explicit SeatPool(int capacity) : remaining_{capacity}
    {
        if (capacity < 0) {
            throw std::invalid_argument{"negative capacity"};
        }
    }

    [[nodiscard]] bool reserve(int count)
    {
        if (count <= 0 || count > remaining_) {
            return false;
        }
        remaining_ -= count;
        return true;
    }

    int remaining() const
    {
        return remaining_;
    }

private:
    int remaining_;
};

int main()
{
    SeatPool balcony{4};
    const bool accepted = balcony.reserve(3);
    const bool rejected = balcony.reserve(2);
    std::cout << accepted << ' ' << rejected << ' ' << balcony.remaining() << '\n';
    try {
        const SeatPool impossible{-1};
    } catch (const std::invalid_argument& error) {
        std::cout << error.what() << '\n';
    }
}
