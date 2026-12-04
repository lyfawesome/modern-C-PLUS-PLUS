#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

struct Entry {
    char category;
    std::uint32_t id;
    char status;
};

std::array<std::uint8_t, 4> encode(std::uint32_t id)
{
    return {
        static_cast<std::uint8_t>(id >> 24), static_cast<std::uint8_t>(id >> 16),
        static_cast<std::uint8_t>(id >> 8), static_cast<std::uint8_t>(id)
    };
}

int main()
{
    std::cout << "member_order=" << (offsetof(Entry, category) < offsetof(Entry, id))
              << " aligned=" << (sizeof(Entry) % alignof(Entry) == 0) << '\n';
    const auto bytes = encode(0x01020304U);
    for (std::size_t index = 0; index < bytes.size(); ++index) {
        std::cout << (index == 0 ? "" : " ") << static_cast<unsigned>(bytes[index]);
    }
    std::cout << '\n';
}
