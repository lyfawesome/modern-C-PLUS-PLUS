#include <iostream>
#include <variant>
#include <vector>

struct MoveMessage { int dx; };
struct JumpMessage { int height; };
using Message = std::variant<MoveMessage, JumpMessage>;

struct Player {
    int x = 0;
    int peak = 0;
};

struct Play {
    Player& player;

    void operator()(MoveMessage m) const { player.x += m.dx; }
    void operator()(JumpMessage m) const { player.peak = m.height; }
};

struct Print {
    void operator()(MoveMessage m) const { std::cout << "move " << m.dx << '\n'; }
    void operator()(JumpMessage m) const { std::cout << "jump " << m.height << '\n'; }
};

int main()
{
    const std::vector<Message> recording{
        MoveMessage{2}, JumpMessage{3}, MoveMessage{-1}
    };
    Player player;
    for (const Message& m : recording) {
        std::visit(Print{}, m);
        std::visit(Play{player}, m);
    }
    std::cout << "x=" << player.x << " peak=" << player.peak << '\n';
}
