#pragma once

#include <map>
#include <string>

#include "game/InteractionSession.h"
#include "game/LocalWorldView.h"
#include "game/RemoteWorld.h"
#include "world/CharacterCatalog.h"
#include "world/ContentIds.h"
#include "world/CropCatalog.h"

namespace game {

// Anima las interacciones del jugador local que el servidor acepta: un
// objeto obtenido abre la ventana de ordeñe o de recogida sobre lo que
// tiene cerca. La recompensa y el inventario los entrega el servidor.
class InteractionStarter {
public:
    // crops: los cultivos de crops.toml; obtener cualquier cosecha abre la
    // animación de recogida.
    InteractionStarter(const RemoteWorld& world, const world::CharacterCatalog& characters,
                       const world::CropCatalog& crops);

    // El servidor aceptó una obtención: según el contenido, arranca la
    // animación que corresponde (los demás contenidos no animan nada).
    void onObtained(const std::string& contentId);

    // Avanza un tick la ventana en curso.
    void advance();

    // Refleja la ventana en el jugador local de la vista.
    void mergePlayer(ViewEntity& player);

private:
    // Un Take cerca de una vaca lista abre la animación de ordeñe.
    void startMilking();

    // Un Take con un huevo o cultivo en las 8 vecinas abre la animación
    // de recogida.
    void startPickup();

    void startPickupAt(const RemotePlayer& self, const std::string& contentId, int cellX,
                       int cellY, int targetId);

    const RemoteWorld& world_;
    const world::CharacterCatalog& characters_;
    const world::CropCatalog& crops_;
    InteractionSession session_;
    world::ContentIds contentIds_;
    // Ítem obtenido -> animación que dispara. Las cosechas (crops.toml)
    // abren la recogida sin fila propia.
    std::map<world::ItemKind, void (InteractionStarter::*)()> starters_;
};

}  // namespace game
