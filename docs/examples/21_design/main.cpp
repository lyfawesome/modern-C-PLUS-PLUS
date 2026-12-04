#include <cstddef>
#include <iostream>
#include <vector>

struct Position { int x; };
struct Command { int entity; int delta; };

void apply(std::vector<Position>& positions, const Command& command)
{
    auto& target = positions.at(static_cast<std::size_t>(command.entity));
    target.x += command.delta;
}

int main()
{
    std::vector<Position> world{{0}, {10}};
    const std::vector<Command> inputs{{1, -2}, {0, 3}, {1, 4}};
    for (const auto& command : inputs) {
        apply(world, command);
    }
    std::cout << world[0].x << ' ' << world[1].x << '\n';
}
