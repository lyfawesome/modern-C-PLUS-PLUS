#include <iostream>
#include <type_traits>
#include <utility>

struct Scanner { void scan() & { std::cout << "scan\n"; } };
struct Empty {};

template<class...>
struct MakeVoid { using type = void; };

template<class T, class = void>
struct Detect : std::false_type {};

template<class T>
struct Detect<T, typename MakeVoid<decltype(std::declval<T&>().scan())>::type>
    : std::true_type {};

template<class T, std::enable_if_t<Detect<T>::value, int> = 0>
void use(T& item) { item.scan(); }

template<class T, std::enable_if_t<!Detect<T>::value, int> = 0>
void use(T&) {}

int main()
{
    Scanner scanner;
    Empty other;
    use(scanner);
    use(other);
}
