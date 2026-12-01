#pragma once

#include "world/DialogCatalog.h"
#include "world/ScenePixelMapper.h"

namespace world {

class DialogLayout {
public:
    explicit DialogLayout(const DialogData& data);

    PixelRect dialogRect(const PixelRect& anchorBox) const;

    PixelRect contentRect(const PixelRect& dialogBox) const;

private:
    DialogData data_;
};

}  // namespace world
