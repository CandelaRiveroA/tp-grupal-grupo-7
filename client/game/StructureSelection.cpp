#include "game/StructureSelection.h"

#include "game/AreaProximity.h"
#include "game/GameConstants.h"
#include "game/LocalReach.h"
#include "world/ElementLayout.h"
#include "world/TopmostHit.h"

namespace game {

StructureSelection::StructureSelection(const world::SceneDescription& scene, int cellPixelSize) {
    reindex(scene, cellPixelSize);
}

void StructureSelection::reindex(const world::SceneDescription& scene, int cellPixelSize) {
    entries_.clear();
    const world::ScenePixelMapper mapper(cellPixelSize);
    for (const world::SceneStructure& structure: scene.structures) {
        if (structure.action == world::StructureAction::None ||
            structure.elementIndex >= scene.elements.size()) {
            continue;
        }
        // La misma geometría que usa el renderer para el elemento:
        // lo que se toca es lo que se dibuja.
        const world::ElementPlacement& element = scene.elements[structure.elementIndex];
        const world::ElementLayout layout(scene.tilesets.at(element.tileset), element,
                                          mapper.toPixels(element.at, element.span));
        entries_.push_back(Entry{layout.bounds(), structure});
    }
}

StructureClick StructureSelection::clickAt(const world::PixelPoint& worldPoint,
                                           const LocalWorldView& view) const {
    StructureClick click;
    const Entry* entry = entryAt(worldPoint);
    if (entry == nullptr) {
        return click;
    }
    click.hit = true;
    click.structure = &entry->structure;
    click.inRange = LocalReach().near(view, entry->structure.at, entry->structure.span);
    return click;
}

bool StructureSelection::hits(const world::PixelPoint& worldPoint,
                              const LocalWorldView& view) const {
    const Entry* entry = entryAt(worldPoint);
    return entry != nullptr && LocalReach().near(view, entry->structure.at, entry->structure.span);
}

const StructureSelection::Entry* StructureSelection::entryAt(
        const world::PixelPoint& worldPoint) const {
    const std::optional<std::size_t> index = world::TopmostHit().find(
            entries_, worldPoint,
            [](const Entry& entry, std::size_t) -> std::optional<world::PixelRect> {
                return entry.bounds;
            });
    return index.has_value() ? &entries_[*index] : nullptr;
}


}  // namespace game
