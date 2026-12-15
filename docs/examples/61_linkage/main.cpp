#include "score.hpp"
#include <iostream>

int main()
{
    ++mine;
    ++ours;
    mark();
    std::cout << "main " << mine << ' ' << ours << '\n';
    std::cout << "peer " << peerMine() << ' ' << peerOurs() << '\n';
}
