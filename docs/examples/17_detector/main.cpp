#include <iostream>
#include <type_traits>
#include <utility>

struct AtDesk { void scan() & { std::cout << "desk\n"; } };
struct TemporaryOnly { void scan() && {} };

template<class T, class = void>
struct OldProbe : std::false_type {};

template<class T>
struct OldProbe<T, std::void_t<decltype(std::declval<T>().scan())>> : std::true_type {};

template<class T, class = void>
struct LvalueProbe : std::false_type {};

template<class T>
struct LvalueProbe<T, std::void_t<decltype(std::declval<T&>().scan())>>
    : std::true_type {};

template<class T>
void call(T& device)
{
    std::cout << OldProbe<T>::value << ' ' << LvalueProbe<T>::value << '\n';
    if constexpr (LvalueProbe<T>::value) {
        device.scan();
    }
}

int main()
{
    AtDesk desk;
    TemporaryOnly temporary;
    call(desk);
    call(temporary);
}
