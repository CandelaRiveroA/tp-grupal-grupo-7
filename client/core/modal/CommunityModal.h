#pragma once

#include <map>

#include "core/modal/ModalPopup.h"
#include "game/CommunityBoardResolver.h"
#include "game/CommunityPopupState.h"
#include "sdl/render/CommunityPopupPainter.h"
#include "world/CommunityPopupStyle.h"

namespace game {
class GameClient;
}
namespace sdl {
class InventoryHud;
class SdlContext;
class SheetCache;
class TextRenderer;
}
namespace world {
class CharacterCatalog;
class CommunityCatalog;
class ContentCatalog;
class CropCatalog;
}

namespace core {

// El tablón del Centro Comunitario: páginas, ayuda y botón de donar.
class CommunityModal : public ModalPopup {
public:
	CommunityModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
		       sdl::TextRenderer& text, sdl::SheetCache& sheets,
		       const world::ContentCatalog& content, const world::CropCatalog& crops,
		       const world::CharacterCatalog& characters,
		       const world::CommunityCatalog& catalog, game::GameClient& client);

	void open();

	bool isOpen() const override;
	void close() override;
	// ESC: con la ayuda abierta cierra solo la ayuda.
	bool dismiss(int iteration) override;
	void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
	bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
	void draw(const ModalFrame& frame) override;

private:
	enum class Control { None, Help, PrevPage, NextPage, Donate };

	Control controlAt(const world::PixelPoint& point) const;
	void openHelp();
	void prevPage();
	void nextPage();
	void donate();

	sdl::SdlContext& context_;
	sdl::TextRenderer& text_;
	const world::CommunityCatalog& catalog_;
	game::GameClient& client_;
	game::CommunityBoardResolver resolver_;
	sdl::CommunityPopupPainter painter_;
	game::CommunityPopupState state_;
	std::map<Control, void (CommunityModal::*)()> actions_;
};

}  // namespace core
