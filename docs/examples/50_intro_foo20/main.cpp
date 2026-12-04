#include <iostream>

struct WithFoo {
    void foo() { std::cout << "foo\n"; }
};

struct WithoutFoo {};

void try_call_foo(auto& object)
{
    if constexpr (requires { object.foo(); }) {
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
