#include "fare.hpp"

int fare(int zones)
{
    if (zones <= 0) {
        return 250;
    }
    return 250 + zones * 100;
}
