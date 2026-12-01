#include "WindowConfig.h"

#include <utility>

namespace core {

WindowConfig::WindowConfig(int width, int height, std::string title, std::string iconPath):
        width_(width),
        height_(height),
        title_(std::move(title)),
        iconPath_(std::move(iconPath)),
        closeBehavior_(CloseBehavior::StopLoopThenQuit) {}

int WindowConfig::width() const { return width_; }

int WindowConfig::height() const { return height_; }

const std::string& WindowConfig::title() const { return title_; }

const std::string& WindowConfig::iconPath() const { return iconPath_; }

CloseBehavior WindowConfig::closeBehavior() const { return closeBehavior_; }

}  // namespace core
