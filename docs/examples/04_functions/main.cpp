#include <iostream>

int discounted(int cents, int coupon)
{
    if (coupon >= cents) {
        return 0;
    }
    return cents - coupon;
}

bool reserve(int& free, int requested)
{
    if (requested <= 0 || requested > free) {
        return false;
    }
    free -= requested;
    return true;
}

int main()
{
    int free{5};
    const int price{discounted(500, 80)};
    const bool first = reserve(free, 2);
    const bool second = reserve(free, 4);
    std::cout << "price=" << price << " first=" << first
              << " second=" << second << " free=" << free << '\n';
}
