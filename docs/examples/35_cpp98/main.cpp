#include <iostream>

struct Scanner { void scan() { std::cout << "scan\n"; } };
struct Empty {};

template<class T> struct ScanMode { enum { enabled = false }; };
template<> struct ScanMode<Scanner> { enum { enabled = true }; };

template<bool Enabled>
struct Route {
    template<class T> static void call(T&) {}
};

template<>
struct Route<true> {
    template<class T> static void call(T& item) { item.scan(); }
};

template<class T>
void scan_if_allowed(T& item)
{
    Route<ScanMode<T>::enabled>::call(item);
}

int main()
{
    Scanner scanner;
    Empty other;
    scan_if_allowed(scanner);
    scan_if_allowed(other);
}
