#include <iostream>
#include <memory>
#include <utility>

struct Ticket {
    int seat;
};

void show(const Ticket& ticket)
{
    std::cout << "seat=" << ticket.seat << '\n';
}

int main()
{
    auto issued = std::make_unique<Ticket>(8);
    show(*issued);
    auto archive = std::move(issued);
    std::cout << "moved=" << (issued == nullptr) << '\n';
    show(*archive);

    auto board = std::make_shared<Ticket>(9);
    std::weak_ptr<Ticket> monitor = board;
    auto kiosk = board;
    board.reset();
    if (auto live = monitor.lock()) {
        show(*live);
    }
    kiosk.reset();
    std::cout << "expired=" << monitor.expired() << '\n';
}
