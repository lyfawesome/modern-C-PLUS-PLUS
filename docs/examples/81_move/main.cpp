#include <iostream>
#include <memory>
#include <utility>

struct Photo {
    int number;
};

using Picture = std::unique_ptr<Photo>;

void discard(Picture&& photo, Picture& bin, bool confirmed)
{
    std::cout << "preview " << photo->number << '\n';
    if (confirmed) {
        bin = std::move(photo);
    }
}

int main()
{
    auto album = std::make_unique<Photo>(Photo{42});
    Picture bin;
    discard(std::move(album), bin, false);
    std::cout << "cancelled, album " << album->number << '\n';

    discard(std::move(album), bin, true);
    std::cout << "album empty=" << !album << ", bin " << bin->number << '\n';

    album = std::move(bin);
    std::cout << "restored " << album->number << ", bin empty=" << !bin << '\n';
}
