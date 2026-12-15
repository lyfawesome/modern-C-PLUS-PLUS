#include <concepts>
#include <iostream>
#include <string>
#include <utility>

struct Photo {
    std::string title;
    decltype(auto) name(this auto&& self) {
        return (std::forward<decltype(self)>(self).title);
    }
    decltype(auto) copy(this auto&& self) {
        return std::forward<decltype(self)>(self).title;
    }
};

int main()
{
    Photo photo{"IMG_0001"};
    const Photo& album = photo;
    static_assert(std::same_as<decltype(photo.name()), std::string&>);
    static_assert(std::same_as<decltype(album.name()), const std::string&>);
    static_assert(std::same_as<decltype(std::move(photo).name()), std::string&&>);
    static_assert(std::same_as<decltype(std::move(album).name()), const std::string&&>);
    static_assert(std::same_as<decltype(photo.copy()), std::string>);

    photo.copy() = "moon";
    std::cout << album.name() << '\n';
    photo.name() = "moon";
    std::cout << album.name() << '\n';
    auto saved = Photo{"sun"}.name();
    std::cout << saved << '\n';
}
