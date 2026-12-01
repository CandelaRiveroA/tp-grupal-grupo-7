#pragma once

namespace world {

class HourWindow {
public:
    HourWindow() = default;
    HourWindow(int from, int to);

    bool contains(int hour) const;

    bool valid() const;

    int from() const;
    int to() const;

private:
    int normalize(int hour) const;

    int from_ = 0;
    int to_ = 0;
};

}  // namespace world
