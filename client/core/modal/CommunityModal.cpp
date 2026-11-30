#include "core/modal/CommunityModal.h"

#include <cstdint>
#include <vector>

#include "game/GameClient.h"
#include "sdl/context/SdlContext.h"
#include "sdl/render/TextRenderer.h"
#include "world/CommunityCatalog.h"

namespace core {

CommunityModal::CommunityModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
			       sdl::TextRenderer& text, sdl::SheetCache& sheets,
			       const world::ContentCatalog& content, const world::CropCatalog& crops,
			       const world::CharacterCatalog& characters,
			       const world::CommunityCatalog& catalog, game::GameClient& client)
	: context_(context),
	  text_(text),
	  catalog_(catalog),
	  client_(client),
	  resolver_(catalog),
	  painter_(context, inventoryHud, text, sheets, content, crops, characters, catalog),
	  state_(),
	  actions_{
		  {Control::Help, &CommunityModal::openHelp},
		  {Control::PrevPage, &CommunityModal::prevPage},
		  {Control::NextPage, &CommunityModal::nextPage},
		  {Control::Donate, &CommunityModal::donate},
	  } {}

void CommunityModal::open() { state_.open(); }

bool CommunityModal::isOpen() const { return state_.isOpen(); }

void CommunityModal::close() { state_.close(); }

bool CommunityModal::dismiss(const int /*iteration*/) {
	if (state_.isHelpOpen()) {
		state_.closeHelp();
	} else {
		state_.close();
	}
	return true;
}

CommunityModal::Control CommunityModal::controlAt(const world::PixelPoint& point) const {
	if (state_.isHelpOpen()) {
		return Control::None;
	}
	const std::vector<world::CommunitySetDef>& sets = catalog_.sets();
	if (sets.empty()) {
		return Control::None;
	}
	const world::CommunityPopupLayout layout(context_.width(), context_.height(),
						 catalog_.style());
	const world::CommunitySetDef& active = sets[state_.pageIndex(sets.size())];
	const int titleWidth = text_.textWidth(active.title, catalog_.style().header.titleSize, true);
	if (layout.hitsHelpButton(titleWidth, point.x, point.y)) {
		return Control::Help;
	}
	if (layout.modal().hitsLeftArrow(point.x, point.y)) {
		return Control::PrevPage;
	}
	if (layout.modal().hitsRightArrow(point.x, point.y)) {
		return Control::NextPage;
	}
	if (layout.hitsDonateButton(active.donatable, point.x, point.y)) {
		return Control::Donate;
	}
	return Control::None;
}

void CommunityModal::onClick(const game::PointerClick& click, const ModalFrame& /*frame*/) {
	if (state_.isHelpOpen()) {
		state_.closeHelp();
		return;
	}
	const auto action = actions_.find(controlAt(world::PixelPoint{click.x, click.y}));
	if (action != actions_.end()) {
		(this->*(action->second))();
	}
}

bool CommunityModal::overControl(const world::PixelPoint& point,
				 const ModalFrame& /*frame*/) const {
	return controlAt(point) != Control::None;
}

void CommunityModal::draw(const ModalFrame& frame) {
	// Los números los manda la fuente de estado y pueden cambiar con el
	// popup abierto: las secciones se resuelven en cada frame.
	const std::vector<world::CommunitySection> sections = resolver_.sectionsFrom(frame.state);
	painter_.draw(sections, state_.pageIndex(sections.size()), state_.isHelpOpen(),
		      frame.iteration, context_.width(), context_.height());
}

void CommunityModal::openHelp() { state_.openHelp(); }

void CommunityModal::prevPage() { state_.prevPage(catalog_.sets().size()); }

void CommunityModal::nextPage() { state_.nextPage(catalog_.sets().size()); }

void CommunityModal::donate() {
	const std::vector<world::CommunitySetDef>& sets = catalog_.sets();
	if (sets.empty()) {
		return;
	}
	const world::CommunitySetDef& active = sets[state_.pageIndex(sets.size())];
	if (active.donatable) {
		client_.donateToCommunityCenter(static_cast<uint8_t>(active.id));
	}
}

}  // namespace core
