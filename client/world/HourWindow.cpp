#include "world/HourWindow.h"

#include "world/AudioKeys.h"

namespace world {

HourWindow::HourWindow(const int from, const int to): from_(from), to_(to) {}

bool HourWindow::contains(const int hour) const {
    const int normalized = normalize(hour);
    if (from_ < to_) {
        return normalized >= from_ && normalized < to_;
    }
    return normalized >= from_ || normalized < to_;
}

bool HourWindow::valid() const {
    return from_ >= 0 && from_ < kHoursPerDay && to_ >= 0 && to_ <= kHoursPerDay && from_ != to_;
}

int HourWindow::from() const { return from_; }

int HourWindow::to() const { return to_; }

int HourWindow::normalize(const int hour) const {
    return ((hour % kHoursPerDay) + kHoursPerDay) % kHoursPerDay;
}

}  // namespace world
