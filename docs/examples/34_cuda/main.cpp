#include <array>
#include <iostream>
#include <stdexcept>

void double_on_device(int* output, const int* input, int count);

int main()
{
    const std::array input{1, 2, 3, 4, 5};
    std::array<int, 5> output{};
    try {
        double_on_device(output.data(), input.data(), static_cast<int>(input.size()));
    } catch (const std::runtime_error& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    for (const int value : output) {
        std::cout << value << '\n';
    }
}
