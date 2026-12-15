#include <array>
#include <iostream>

int main()
{
    const std::array input{1, 2, 3, 4, 5};
    constexpr int count = static_cast<int>(input.size());
    constexpr int threads = 4;
    constexpr int blocks = 1 + (count - 1) / threads;
    for (int block = 0; block < blocks; ++block) {
        for (int thread = 0; thread < threads; ++thread) {
            int i = block * threads + thread;
            std::cout << block << ' ' << thread << " -> " << i;
            if (i < count) std::cout << " : " << input[i] * 2 << '\n';
            else std::cout << " : skip\n";
        }
    }
}
