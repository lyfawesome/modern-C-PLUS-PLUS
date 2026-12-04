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
struct HasFoo<T, std::void_t<decltype(std::declval<T&>().foo())>> : std::true_type {};

template<class T>
void try_call_foo(T& object)
{
    if constexpr (HasFoo<T>::value) {
        object.foo();
    }
}

int main()
{
    WithFoo yes;
    WithoutFoo no;
    try_call_foo(yes);
    try_call_foo(no);
    std::cout << "done\n";
}
