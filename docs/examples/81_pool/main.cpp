#include <array>
#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <new>
#include <string>
#include <vector>

int main()
{
    alignas(std::max_align_t) std::array<std::byte, 4096> storage{};
    std::pmr::monotonic_buffer_resource pool{
        storage.data(), storage.size(), std::pmr::null_memory_resource()
    };

    std::pmr::vector<std::string> loose{&pool};
    loose.emplace_back(8192, 'x');
    std::cout << "ordinary string size=" << loose.front().size() << '\n';

    std::pmr::vector<std::pmr::string> tight{&pool};
    tight.emplace_back("abc");
    std::cout << "same resource="
              << (tight.front().get_allocator().resource() == &pool) << '\n';
    try {
        tight.emplace_back(8192, 'x');
    } catch (const std::bad_alloc&) {
        std::cout << "rejected, first=" << tight.front() << '\n';
    }
    auto copy = tight;
    std::cout << "copy uses pool="
              << (copy.get_allocator().resource() == &pool) << '\n';
    decltype(tight) another{tight, &pool};
    std::cout << "explicit copy uses pool="
              << (another.front().get_allocator().resource() == &pool) << '\n';
}
