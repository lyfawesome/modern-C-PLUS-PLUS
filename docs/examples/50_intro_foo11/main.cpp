#include <iostream>
#include <type_traits>
#include <utility>

struct WithFoo {
    void foo() { std::cout << "foo\n"; }
};

struct WithoutFoo {};

template<class T, class = void>
struct HasFoo : std::false_type {};

template<class T>
struct HasFoo<T, decltype(static_cast<void>(std::declval<T&>().foo()), void())>
    : std::true_type {};

template<class T, typename std::enable_if<HasFoo<T>::value, int>::type = 0>
void try_call_foo(T& object)
{
    object.foo();
}

template<class T, typename std::enable_if<!HasFoo<T>::value, int>::type = 0>
void try_call_foo(T&) {}

int main()
{
    WithFoo yes;
    WithoutFoo no;
    try_call_foo(yes);
    try_call_foo(no);
    std::cout << "done\n";
}
