#include <iostream>
#include <stdexcept>

class Lease {
public:
    explicit Lease(int& available) : available_{available}
    {
        if (available_ <= 0) {
            throw std::runtime_error{"no spare key"};
        }
        --available_;
    }

    ~Lease()
    {
        ++available_;
    }

    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;

private:
    int& available_;
};

void inspect(int& available)
{
    const Lease key{available};
    std::cout << "inside=" << available << '\n';
    throw std::runtime_error{"inspection stopped"};
}

int main()
{
    int keys{1};
    try {
        inspect(keys);
    } catch (const std::runtime_error& error) {
        std::cout << error.what() << '\n';
    }
    std::cout << "after=" << keys << '\n';
}
