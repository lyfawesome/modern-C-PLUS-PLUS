#include <array>
#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <new>
#include <vector>

int main()
{
    alignas(std::max_align_t) std::array<std::byte, 1024> storage{};
    std::pmr::monotonic_buffer_resource pool{
        storage.data(), storage.size(), std::pmr::null_memory_resource()
    };

    {
        std::pmr::vector<int> counts{&pool};
        counts.assign({4, 7});
        std::cout << "first=" << counts.front() << " size=" << counts.size() << '\n';
        try {
            (void)pool.allocate(4096);
        } catch (const std::bad_alloc&) {
            std::cout << "budget exhausted\n";
        }
    }
    pool.release();
}
