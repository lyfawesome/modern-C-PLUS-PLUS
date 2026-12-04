#include "fare.hpp"

namespace transit {
int fare(int zones)
{
    return 250 + zones * 150;
}
}
