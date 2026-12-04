#include <iostream>
#include <type_traits>
#include <utility>

struct WithFoo {
    void foo() { std::cout << "foo\n"; }
};

struct WithoutFoo {};

template<class...>
using void_t = void;

template<class T, class = void>
struct HasFoo : std::false_type {};

template<class T>
struct HasFoo<T, void_t<decltype(std::declval<T&>().foo())>> : std::true_type {};

template<class T, std::enable_if_t<HasFoo<T>::value, int> = 0>
void try_call_foo(T& object)
{
    object.foo();
}

template<class T, std::enable_if_t<!HasFoo<T>::value, int> = 0>
void try_call_foo(T&) {}

int main()
{
    WithFoo yes;
    WithoutFoo no;
    try_call_foo(yes);
    try_call_foo(no);
    std::cout << "done\n";
}
