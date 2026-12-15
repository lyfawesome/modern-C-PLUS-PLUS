#include <cstdio>

struct Labrador {
    void intro() { std::puts("Labrador"); }
    void bark() { std::puts("woof"); }
};

struct Shiba {
    void bark() { std::puts("wow"); }
};

template<class T>
concept Barks = requires(T& dog) { dog.bark(); };

template<class T>
concept Introduces = Barks<T> && requires(T& dog) { dog.intro(); };

void greet(Barks auto&) {}

void greet(Introduces auto& dog) { dog.intro(); }

void feeder(Barks auto& dog)
{
    greet(dog);
    dog.bark();
    dog.bark();
}

int main()
{
    Labrador lab;
    Shiba shiba;
    feeder(lab);
    feeder(shiba);
}
