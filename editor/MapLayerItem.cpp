#include "MapLayerItem.h"

#include <QColor>
#include <QPainter>
#include <QPen>
#include <QStyleOptionGraphicsItem>
#include <algorithm>
#include <cmath>

#include "Constants.h"
#include "MarkerSprites.h"
#include "TilesetCache.h"
#include "WorldPainter.h"
#include "common/world_model/Map.h"
#include "common/world_model/MapObject.h"
#include "common/world_model/Marker.h"
#include "common/world_model/Portal.h"
#include "common/world_model/PrefabCatalog.h"
#include "common/world_model/World.h"

MapLayerItem::MapLayerItem(const worldmodel::PrefabCatalog& catalog,
			   const TilesetCache& tilesets,
			   const MarkerSprites& markerSprites)
	: catalog_(catalog),
	  tilesets_(tilesets),
	  markerSprites_(markerSprites),
	  portalSprite_(editor::kPortalSpritePath),
	  arrivalSprite_(editor::kPortalArrivalSpritePath),
	  previewChecks_{
		  {EditorTool::Place, &MapLayerItem::hasPrefabPreview},
		  {EditorTool::Move, &MapLayerItem::hasMovePreview},
		  {EditorTool::PlacePortal, &MapLayerItem::alwaysPreview},
		  {EditorTool::PickTarget, &MapLayerItem::alwaysPreview},
	  },
	  previewDrawers_{
		  {EditorTool::Place, &MapLayerItem::drawPrefabPreview},
		  {EditorTool::Move, &MapLayerItem::drawMovePreview},
		  {EditorTool::PlacePortal,
		   &MapLayerItem::drawPlacePortalPreview},
		  {EditorTool::PickTarget,
		   &MapLayerItem::drawPickTargetPreview},
	  },
	  movePreviewDrawers_{
		  {MoveKind::Object, &MapLayerItem::drawMoveObjectPreview},
		  {MoveKind::Marker, &MapLayerItem::drawMoveMarkerPreview},
		  {MoveKind::Portal, &MapLayerItem::drawMovePortalPreview},
	  } {}

void MapLayerItem::setMap(const worldmodel::Map* map) {
	prepareGeometryChange();
	map_ = map;
	update();
}

void MapLayerItem::setWorld(const worldmodel::World* world) {
	world_ = world;
	update();
}

void MapLayerItem::setShowCollision(bool show) {
	if (showCollision_ == show) {
		return;
	}
	showCollision_ = show;
	update();
}

void MapLayerItem::setTool(EditorTool tool) {
	if (tool_ == tool) {
		return;
	}
	const bool hadPreview = hasPreview();
	tool_ = tool;
	if (hadPreview || hasPreview()) {
		update();
	}
}

void MapLayerItem::setActivePrefab(const worldmodel::PrefabDef* prefab) {
	const std::optional<worldmodel::MarkerKind> nextMarker =
		prefab != nullptr ? std::nullopt : placingMarker_;
	if (activePrefab_ == prefab && placingMarker_ == nextMarker) {
		return;
	}
	const bool hadPreview = hasPreview();
	activePrefab_ = prefab;
	placingMarker_ = nextMarker;
	if (hadPreview || hasPreview()) {
		update();
	}
}

void MapLayerItem::setPlacingMarker(std::optional<worldmodel::MarkerKind> kind) {
	const worldmodel::PrefabDef* nextPrefab =
		kind.has_value() ? nullptr : activePrefab_;
	if (placingMarker_ == kind && activePrefab_ == nextPrefab) {
		return;
	}
	const bool hadPreview = hasPreview();
	placingMarker_ = kind;
	activePrefab_ = nextPrefab;
	if (hadPreview || hasPreview()) {
		update();
	}
}

void MapLayerItem::clearPlacement() {
	if (activePrefab_ == nullptr && !placingMarker_.has_value()) {
		return;
	}
	const bool hadPreview = hasPreview();
	activePrefab_ = nullptr;
	placingMarker_.reset();
	if (hadPreview) {
		update();
	}
}

void MapLayerItem::setMoveTarget(std::optional<MoveTarget> target) {
	const bool hadPreview = hasPreview();
	moveTarget_ = target;
	if (hadPreview || hasPreview()) {
		update();
	}
}

void MapLayerItem::setPortalPreview(worldmodel::PortalKind kind, int width,
				    int height) {
	portalPreviewKind_ = kind;
	portalPreviewW_ = std::max(1, width);
	portalPreviewH_ = std::max(1, height);
	if (hasPreview()) {
		update();
	}
}

void MapLayerItem::setHoverCell(std::optional<worldmodel::TilePos> cell) {
	if (hoverCell_ == cell) {
		return;
	}
	const bool hadPreview = hasPreview();
	hoverCell_ = cell;
	if (hadPreview || hasPreview()) {
		update();
	}
}

bool MapLayerItem::hasValidMap() const {
	return map_ != nullptr && map_->width > 0 && map_->height > 0 &&
	       map_->tileSize > 0;
}

QRectF MapLayerItem::boundingRect() const {
	if (!hasValidMap()) {
		return QRectF();
	}
	return QRectF(0, 0, map_->width * map_->tileSize,
		      map_->height * map_->tileSize);
}

void MapLayerItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
			 QWidget*) {
	if (!hasValidMap()) {
		return;
	}

	const int ts = map_->tileSize;
	const QRectF exposed = option->exposedRect;
	const int minCol = std::max(0, static_cast<int>(std::floor(exposed.left() / ts)));
	const int maxCol = std::min(map_->width - 1,
				    static_cast<int>(std::floor(exposed.right() / ts)));
	const int minRow = std::max(0, static_cast<int>(std::floor(exposed.top() / ts)));
	const int maxRow = std::min(map_->height - 1,
				    static_cast<int>(std::floor(exposed.bottom() / ts)));
	if (minCol > maxCol || minRow > maxRow) {
		return;
	}

	WorldPainter().paintWorldLayers(painter, *map_, tilesets_, minCol,
					maxCol, minRow, maxRow);
	drawMarkersAndPortals(painter, ts, minCol, maxCol, minRow, maxRow);
	drawCellGrid(painter, ts, minCol, maxCol, minRow, maxRow);

	if (showCollision_) {
		drawCollisionOverlay(painter, ts, minCol, maxCol, minRow, maxRow);
	}
	if (hasPreview()) {
		drawPlacementPreview(painter, ts);
	}
}

bool MapLayerItem::hasPreview() const {
	if (!map_ || !hoverCell_.has_value() || !map_->contains(*hoverCell_)) {
		return false;
	}
	const auto it = previewChecks_.find(tool_);
	return it != previewChecks_.end() && (this->*(it->second))();
}

bool MapLayerItem::hasPrefabPreview() const {
	return activePrefab_ != nullptr || placingMarker_.has_value();
}

bool MapLayerItem::hasMovePreview() const {
	if (!moveTarget_.has_value()) {
		return false;
	}
	if (moveTarget_->kind == MoveKind::Object) {
		return moveTarget_->index < map_->objects.size();
	}
	if (moveTarget_->kind == MoveKind::Marker) {
		return moveTarget_->index < map_->markers.size();
	}
	return moveTarget_->index < map_->portals.size();
}

bool MapLayerItem::alwaysPreview() const {
	return true;
}

void MapLayerItem::drawPlacementPreview(QPainter* painter, int ts) const {
	const auto it = previewDrawers_.find(tool_);
	if (it == previewDrawers_.end()) {
		return;
	}
	painter->save();
	painter->setClipRect(boundingRect());
	(this->*(it->second))(painter, ts);
	painter->restore();
}

void MapLayerItem::drawPrefabPreview(QPainter* painter, int ts) const {
	if (placingMarker_.has_value()) {
		drawMarkerPreview(painter, ts, *placingMarker_);
		return;
	}
	const int x = hoverCell_->column * ts;
	const int y = hoverCell_->row * ts;
	const int w = activePrefab_->width * ts;
	const int h = activePrefab_->height * ts;
	const bool valid = map_->fits(*hoverCell_, activePrefab_->width,
				      activePrefab_->height);
	painter->setOpacity(editor::kGhostOpacity);
	painter->drawPixmap(
		x, y,
		tilesets_.tilePixmap(activePrefab_->tile, activePrefab_->width,
				     activePrefab_->height));
	painter->setOpacity(1.0);
	painter->setPen(QPen(
		valid ? QColor(40, 210, 80) : QColor(220, 50, 50), 0));
	painter->setBrush(Qt::NoBrush);
	painter->drawRect(x, y, w, h);
}

void MapLayerItem::drawMarkerPreview(QPainter* painter, int ts,
				     worldmodel::MarkerKind kind) const {
	const worldmodel::MarkerSpec spec = rules_.markerSpec(kind);
	const worldmodel::TilePos origin =
		rules_.markerOrigin(kind, *hoverCell_);
	const QRect rect(origin.column * ts, origin.row * ts, spec.width * ts,
			 spec.height * ts);
	painter->setOpacity(editor::kGhostOpacity);
	painter->drawPixmap(rect, markerSprites_.sprite(kind));
	painter->setOpacity(1.0);
	const bool valid = rules_.canPlaceMarker(*map_, kind, *hoverCell_);
	painter->setPen(
		QPen(valid ? QColor(0, 230, 255) : QColor(240, 60, 60), 0));
	painter->setBrush(Qt::NoBrush);
	painter->drawRect(rect);
}

void MapLayerItem::drawMovePreview(QPainter* painter, int ts) const {
	const auto it = movePreviewDrawers_.find(moveTarget_->kind);
	if (it != movePreviewDrawers_.end()) {
		(this->*(it->second))(painter, ts);
	}
}

void MapLayerItem::drawMoveObjectPreview(QPainter* painter, int ts) const {
	const auto& obj = map_->objects[moveTarget_->index];
	const int x = hoverCell_->column * ts;
	const int y = hoverCell_->row * ts;
	painter->setOpacity(editor::kGhostOpacity);
	painter->drawPixmap(
		x, y, tilesets_.tilePixmap(obj.tile, obj.width, obj.height));
	painter->setOpacity(1.0);
	painter->setPen(QPen(QColor(255, 255, 255, 220), 0));
	painter->setBrush(Qt::NoBrush);
	painter->drawRect(x, y, obj.width * ts, obj.height * ts);
}

void MapLayerItem::drawMoveMarkerPreview(QPainter* painter, int ts) const {
	drawMarkerPreview(painter, ts, map_->markers[moveTarget_->index].kind);
}

void MapLayerItem::drawPortalPreviewBox(QPainter* painter, int ts,
					  worldmodel::PortalKind kind,
					  int width, int height) const {
	const int x = hoverCell_->column * ts;
	const int y = hoverCell_->row * ts;
	if (const worldmodel::PrefabDef* prefab =
		    portalPrefabs_.prefabFor(kind, catalog_)) {
		painter->setOpacity(editor::kGhostOpacity);
		painter->drawPixmap(
			x, y,
			tilesets_.tilePixmap(prefab->tile, prefab->width,
					     prefab->height));
		painter->setOpacity(1.0);
	}
	painter->setPen(QPen(QColor(190, 100, 255), 0));
	painter->setBrush(QColor(170, 70, 230, 140));
	painter->drawRect(x, y, width * ts, height * ts);
}

void MapLayerItem::drawMovePortalPreview(QPainter* painter, int ts) const {
	const auto& portal = map_->portals[moveTarget_->index];
	drawPortalPreviewBox(painter, ts, portal.kind, portal.width,
			     portal.height);
}

void MapLayerItem::drawPlacePortalPreview(QPainter* painter, int ts) const {
	drawPortalPreviewBox(painter, ts, portalPreviewKind_, portalPreviewW_,
			     portalPreviewH_);
}

void MapLayerItem::drawPickTargetPreview(QPainter* painter, int ts) const {
	painter->setPen(QPen(QColor(40, 230, 110), 0));
	painter->setBrush(QColor(40, 230, 110, 90));
	painter->drawRect(hoverCell_->column * ts, hoverCell_->row * ts,
			  portalPreviewW_ * ts, portalPreviewH_ * ts);
}

void MapLayerItem::drawMarkersAndPortals(QPainter* painter, int ts, int minCol,
					 int maxCol, int minRow,
					 int maxRow) const {
	painter->setPen(QPen(QColor(0, 230, 255, 200), 0));
	painter->setBrush(Qt::NoBrush);
	for (const auto& marker : map_->markers) {
		const worldmodel::MarkerSpec spec =
			rules_.markerSpec(marker.kind);
		const worldmodel::TilePos origin =
			rules_.markerOrigin(marker.kind, marker.cell);
		if (areaVisible(origin, spec.width, spec.height, minCol, maxCol,
				minRow, maxRow)) {
			const QRect rect(origin.column * ts, origin.row * ts,
					 spec.width * ts, spec.height * ts);
			painter->drawPixmap(rect,
					    markerSprites_.sprite(marker.kind));
			painter->drawRect(rect);
		}
	}

	const QColor portalBorder(190, 100, 255, 200);
	const QColor portalFill(170, 70, 230, 60);
	for (const auto& portal : map_->portals) {
		if (areaVisible(portal.cell, portal.width, portal.height,
				minCol, maxCol, minRow, maxRow)) {
			drawSpriteArea(painter, ts, portal.cell, portal.width,
				       portal.height, portalSprite_,
				       portalBorder, portalFill);
		}
	}
	drawDoorPortals(painter, ts, minCol, maxCol, minRow, maxRow);
	drawPortalArrivals(painter, ts, minCol, maxCol, minRow, maxRow);
	painter->setBrush(Qt::NoBrush);
}

void MapLayerItem::drawDoorPortals(QPainter* painter, int ts, int minCol,
				   int maxCol, int minRow, int maxRow) const {
	if (!rules_.isInteriorHost(map_->id)) {
		return;
	}
	const QColor portalBorder(190, 100, 255, 200);
	const QColor portalFill(170, 70, 230, 60);
	for (const auto& obj : map_->objects) {
		if (!obj.door.has_value()) {
			continue;
		}
		const bool linksInterior = std::any_of(
			rules_.all().begin(), rules_.all().end(),
			[&](const worldmodel::MapRule& rule) {
				return rule.interiorObject == obj.role &&
				       rule.interiorExitTarget == map_->id;
			});
		if (!linksInterior) {
			continue;
		}
		const int dw = obj.doorWidth > 0 ? obj.doorWidth : 1;
		if (areaVisible(*obj.door, dw, 1, minCol, maxCol, minRow,
				maxRow)) {
			drawSpriteArea(painter, ts, *obj.door, dw, 1,
				       portalSprite_, portalBorder, portalFill);
		}
	}
}

void MapLayerItem::drawPortalArrivals(QPainter* painter, int ts, int minCol,
				      int maxCol, int minRow,
				      int maxRow) const {
	const QColor arrivalBorder(40, 230, 110, 200);
	const QColor arrivalFill(40, 230, 110, 45);
	if (world_ != nullptr) {
		for (const auto& [srcId, srcMap] : world_->maps) {
			(void)srcId;
			for (const auto& portal : srcMap.portals) {
				if (portal.targetMap != map_->id ||
				    !map_->contains(portal.targetCell)) {
					continue;
				}
				if (areaVisible(portal.targetCell, portal.width,
						portal.height, minCol, maxCol,
						minRow, maxRow)) {
					drawSpriteArea(painter, ts,
						       portal.targetCell,
						       portal.width,
						       portal.height,
						       arrivalSprite_,
						       arrivalBorder,
						       arrivalFill);
				}
			}
		}
	}
	const worldmodel::MapRule* rule = rules_.find(map_->id);
	if (rule == nullptr || !rule->interiorObject.has_value()) {
		return;
	}
	for (const auto& portal : map_->portals) {
		if (portal.kind == worldmodel::PortalKind::InteriorExit &&
		    areaVisible(portal.cell, 1, 1, minCol, maxCol, minRow,
				maxRow)) {
			drawSpriteArea(painter, ts, portal.cell, 1, 1,
				       arrivalSprite_, arrivalBorder,
				       arrivalFill);
			break;
		}
	}
}

void MapLayerItem::drawSpriteArea(QPainter* painter, int ts,
				  worldmodel::TilePos origin, int width,
				  int height, const QPixmap& sprite,
				  const QColor& border,
				  const QColor& fill) const {
	painter->setPen(QPen(border, 0));
	painter->setBrush(fill);
	painter->drawRect(origin.column * ts, origin.row * ts, width * ts,
			  height * ts);
	for (int r = 0; r < height; ++r) {
		for (int c = 0; c < width; ++c) {
			painter->drawPixmap(QRect((origin.column + c) * ts,
						  (origin.row + r) * ts, ts,
						  ts),
					    sprite);
		}
	}
}

bool MapLayerItem::areaVisible(worldmodel::TilePos origin, int width, int height,
			       int minCol, int maxCol, int minRow,
			       int maxRow) const {
	return origin.column + width - 1 >= minCol &&
	       origin.column <= maxCol &&
	       origin.row + height - 1 >= minRow && origin.row <= maxRow;
}

void MapLayerItem::drawCellGrid(QPainter* painter, int ts, int minCol, int maxCol,
				int minRow, int maxRow) const {
	// Pen cosmetico (ancho 0) para mantener 1px limpio sin importar el zoom.
	painter->setPen(QPen(QColor(0, 0, 0, 60), 0));
	const int top = minRow * ts;
	const int bottom = (maxRow + 1) * ts;
	const int left = minCol * ts;
	const int right = (maxCol + 1) * ts;

	for (int col = minCol; col <= maxCol + 1; ++col) {
		const int x = col * ts;
		painter->drawLine(x, top, x, bottom);
	}
	for (int row = minRow; row <= maxRow + 1; ++row) {
		const int y = row * ts;
		painter->drawLine(left, y, right, y);
	}
}

void MapLayerItem::drawCollisionOverlay(QPainter* painter, int ts, int minCol,
					int maxCol, int minRow,
					int maxRow) const {
	for (int row = minRow; row <= maxRow; ++row) {
		for (int col = minCol; col <= maxCol; ++col) {
			const std::size_t idx = map_->cellIndex({col, row});
			const bool base = idx < map_->baseCollision.size() &&
					  map_->baseCollision[idx];
			const bool total = idx < map_->collision.size() &&
					   map_->collision[idx];
			if (base) {
				painter->fillRect(col * ts, row * ts, ts, ts,
						  QColor(220, 40, 40, 100));
			} else if (total) {
				painter->fillRect(col * ts, row * ts, ts, ts,
						  QColor(245, 150, 30, 120));
			}
		}
	}
}
