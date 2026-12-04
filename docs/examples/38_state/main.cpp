#include <initializer_list>
#include <iostream>

enum class Gate { waiting, moving, blocked };
enum class Event { start, obstacle, clear, arrive };

Gate update(Gate gate, Event event)
{
    switch (gate) {
    case Gate::waiting:
        return event == Event::start ? Gate::moving : gate;
    case Gate::moving:
        if (event == Event::obstacle) {
            return Gate::blocked;
        }
        return event == Event::arrive ? Gate::waiting : gate;
    case Gate::blocked:
        return event == Event::clear ? Gate::moving : gate;
    }
    return gate;
}

int main()
{
    Gate gate = Gate::waiting;
    for (const Event event : {Event::start, Event::obstacle, Event::arrive,
                              Event::clear, Event::arrive}) {
        gate = update(gate, event);
        const char* name = gate == Gate::waiting ? "waiting" :
                           gate == Gate::moving ? "moving" : "blocked";
        std::cout << name << '\n';
    }
}
