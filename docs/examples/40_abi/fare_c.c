#include "fare_c.h"

int fare_cents(int zones, int* result)
{
    if (!result || zones < 0 || zones > 100) {
        return 1;
    }
    *result = 250 + 100 * zones;
    return 0;
}
