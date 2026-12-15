#include <expected>
#include <iostream>
#include <string_view>
#include <system_error>

using Result = std::expected<int, std::error_code>;

// A simulated file system. Zero is a valid file handle.
Result try_open(std::string_view path)
{
    if (path == "file.txt") return 0;
    if (path == "private.txt")
        return std::unexpected{std::make_error_code(std::errc::permission_denied)};
    return std::unexpected{std::make_error_code(std::errc::no_such_file_or_directory)};
}

Result open_backup(std::string_view path)
{
    auto f = try_open(path);
    if (f) return f;
    if (f.error() != std::errc::no_such_file_or_directory) return f;
    return try_open("file.txt");
}

int main()
{
    for (auto name : {"file.txt", "missing.txt", "private.txt"}) {
        auto f = open_backup(name);
        if (f) std::cout << name << " -> handle " << *f << '\n';
        else if (f.error() == std::errc::permission_denied)
            std::cout << name << " -> denied\n";
        else return 1;
    }
}
