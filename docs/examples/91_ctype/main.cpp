#include <cctype>
#include <iostream>
#include <string>

int main()
{
    std::string text = "\xe4\xb8\xad" "A7";
    int digits = 0;
    for (char& c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (std::isdigit(byte)) ++digits;
        c = static_cast<char>(std::tolower(byte));
    }
    std::cout << "digits=" << digits << " suffix=" << text.substr(3) << '\n';
    std::cout << "prefix preserved=" << (text.substr(0, 3) == "\xe4\xb8\xad") << '\n';
}
