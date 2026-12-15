#include "score.hpp"

void mark()
{
    mine += 10;
    ours += 10;
}

int peerMine() { return mine; }
int peerOurs() { return ours; }
