export module trip.count;

export int remaining(int capacity, int booked)
{
    return capacity - booked;
}
