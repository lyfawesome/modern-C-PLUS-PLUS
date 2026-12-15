#include <cstdio>

extern "C" int pick(int x);

int main()
{
    std::printf("%d %d %d\n", pick(-2), pick(0), pick(2));
}
