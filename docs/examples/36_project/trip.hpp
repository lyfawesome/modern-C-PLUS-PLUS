#ifndef CPP_BOOK_PROJECT_TRIP_HPP
#define CPP_BOOK_PROJECT_TRIP_HPP

#include <iosfwd>
#include <map>
#include <string>
#include <string_view>

class Trips {
public:
    [[nodiscard]] bool add(std::string_view row);
    void print(std::ostream& output) const;

private:
    std::map<std::string, int> stops_;
};

#endif
