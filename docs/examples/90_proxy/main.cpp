#include <iostream>
#include <vector>

int main()
{
    std::vector<int> a{0};
    std::vector<bool> b{false};

    auto i = a[0];
    auto j = b[0];
    i = 1;
    j = true;
    std::cout << "copies " << i << ' ' << j << '\n';
    std::cout << "arrays " << a[0] << ' ' << b[0] << '\n';

    bool saved = b[0];
    b[0] = false;
    std::cout << "now " << j << " saved " << saved << '\n';

    for (auto bit : b) bit = true;
    std::cout << "auto " << b[0] << '\n';
    b[0] = false;
    for (bool bit : b) {
        bit = true;
        std::cout << "local " << bit << " array " << b[0] << '\n';
    }
}
