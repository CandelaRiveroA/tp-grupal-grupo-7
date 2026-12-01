#pragma once

#include "game/LocalWorldView.h"
#include "game/PointerClick.h"
#include "world/PixelBox.h"
#include "world/ScenePixelMapper.h"

namespace core {

struct ModalFrame {
    const game::LocalWorldView& state;
    int iteration;
};

class ModalPopup {
public:
    virtual ~ModalPopup() = default;

    virtual bool isOpen() const = 0;

    virtual void close() = 0;

    virtual bool dismiss(int iteration);

    virtual void update(const ModalFrame& frame);

    virtual void onClick(const game::PointerClick& click, const ModalFrame& frame) = 0;

    virtual bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const = 0;

    virtual void draw(const ModalFrame& frame) = 0;
};

}  // namespace core
