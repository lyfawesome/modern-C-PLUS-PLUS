#include "fare.hpp"

namespace trip {
int fare(int zones)
{
    return 250 + 100 * zones;
}
}
