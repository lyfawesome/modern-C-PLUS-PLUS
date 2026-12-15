#include <algorithm>
#include <iostream>
#include <string>

class Player {
public:
    void move(int delta)
    {
        position_ += std::clamp(delta, -position_, 4 - position_);
    }

    int position() const { return position_; }

private:
    int position_ = 2;
};

void on_key(Player& player, char key)
{
    if (key == 'A') player.move(-1);
    if (key == 'D') player.move(1);
}

void draw(const Player& player)
{
    std::string row(5, '.');
    row.at(player.position()) = '@';
    std::cout << row << " x=" << player.position() << '\n';
}

int main()
{
    int x = 2;
    for (char key : std::string{"DDD"}) {
        if (key == 'D') ++x;
    }
    std::string row(5, '.');
    row.at(std::clamp(x, 0, 4)) = '@';
    std::cout << row << " x=" << x << '\n';

    Player player;
    draw(player);
    for (char key : std::string{"DDDA"}) {
        on_key(player, key);
        draw(player);
    }
}
