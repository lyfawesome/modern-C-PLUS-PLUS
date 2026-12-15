#include <array>
#include <cstdio>
#include <iostream>
#include <memory>
#include <span>

struct ReadResult {
    std::size_t count;
    bool eof;
    bool error;
};

[[nodiscard]] ReadResult readChars(std::FILE &file, std::span<char> dest)
{
    const auto n = std::fread(dest.data(), 1, dest.size(), &file);
    return {n, std::feof(&file) != 0, std::ferror(&file) != 0};
}

int main()
{
    using File = std::unique_ptr<std::FILE, decltype(&std::fclose)>;
    File file{std::fopen("input.txt", "r"), std::fclose};
    if (!file) {
        std::cerr << "cannot open input.txt\n";
        return 1;
    }

    std::array<char, 8> buf{};
    for (;;) {
        const auto [count, eof, error] = readChars(*file, buf);
        std::cout << "read=" << count << " eof=" << eof << " error=" << error << '\n';
        if (error) {
            return 2;
        }
        if (eof) {
            break;
        }
    }
}
