#include <iostream>

struct WithFoo {
    void foo() { std::cout << "foo\n"; }
};

struct WithoutFoo {};

template<class T>
class HasExactFoo {
    template<class U, void (U::*)()>
    struct Match;

    template<class U>
    static char probe(Match<U, &U::foo>*);

    template<class U>
    static char (&probe(...))[2];

public:
    enum { value = sizeof(probe<T>(0)) == 1 };
};

template<bool HasFoo>
struct CallFoo {
    template<class T>
    static void run(T&) {}
};

template<>
struct CallFoo<true> {
    template<class T>
    static void run(T& object) { object.foo(); }
};

template<class T>
void try_call_foo(T& object)
{
    CallFoo<HasExactFoo<T>::value>::run(object);
}

int main()
{
    WithFoo yes;
    WithoutFoo no;
    try_call_foo(yes);
    try_call_foo(no);
    std::cout << "done\n";
}
