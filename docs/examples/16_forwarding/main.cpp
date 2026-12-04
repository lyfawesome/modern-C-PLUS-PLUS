#include <iostream>
#include <string>
#include <utility>

void consume(std::string& name)
{
    name += " stop";
    std::cout << "editable: " << name << '\n';
}

void consume(std::string&& name)
{
    std::cout << "rvalue: " << name << '\n';
}

template<class T>
void relay(T&& value)
{
    consume(std::forward<T>(value));
}

int main()
{
    std::string name{"oak"};
    relay(name);
    relay(std::string{"hill"});
    std::cout << "caller: " << name << '\n';
}
