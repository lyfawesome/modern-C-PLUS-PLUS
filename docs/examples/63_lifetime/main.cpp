#include <iostream>

struct Class {
    char name;
    explicit Class(char n) : name(n) { std::cout << '+' << name << '\n'; }
    ~Class() { std::cout << '-' << name << '\n'; }
};

Class const &pass(Class const &x)
{
    std::cout << "pass " << x.name << '\n';
    return x;
}

int main()
{
    {
        Class const &a = Class{'A'};
        pass(
            Class{'B'}
        );
        std::cout << "still " << a.name << '\n';
    }
    std::cout << "out\n";
}
