#include <iostream>
#include <type_traits>
#include <utility>

struct Scanner { void scan() & { std::cout << "scan\n"; } };
struct Empty {};

template<class T, class = void>
struct Detect : std::false_type {};

template<class T>
struct Detect<T, decltype(static_cast<void>(std::declval<T&>().scan()))>
    : std::true_type {};

template<class T>
typename std::enable_if<Detect<T>::value>::type use(T& item)
{
    item.scan();
}

template<class T>
typename std::enable_if<!Detect<T>::value>::type use(T&) {}

int main()
{
    Scanner scanner;
    Empty other;
    use(scanner);
    use(other);
}
