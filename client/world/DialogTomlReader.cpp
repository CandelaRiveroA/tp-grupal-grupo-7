#include "world/DialogTomlReader.h"

#include <array>

#include "world/ConfigError.h"
#include "world/SpriteVisual.h"
#include "world/DialogKeys.h"

namespace world {

using tomlcfg::TomlDocument;

DialogTomlReader::DialogTomlReader(const TomlDocument& doc): doc_(doc)
	, indicationBindings_{{
		{Indication::ReadyToMilk, "ready_to_milk", true},
		{Indication::ReadyToWater, "ready_to_water", true},
		{Indication::NoEnergy, "no_energy", true},
		{Indication::GiftThanks, "gift_thanks", false},
	  }} {}

std::string DialogTomlReader::join(const std::string& base,
				   const std::string& key) const {
	return base + "." + key;
}

std::string DialogTomlReader::idx(const std::string& base,
				  std::size_t i) const {
	return base + "[" + std::to_string(i) + "]";
}

DialogAnimation DialogTomlReader::readAnimation(
	const std::string& base) const {
	DialogAnimation animation;

	// Hoja/celda/tamaño de los frames con el parser compartido (la
	// celda de cada frame está en `frames`, no en `at`).
	animation.sprite = SpriteVisual(doc_, base);

	const std::string framesPath = join(base, kDialogFrames);
	const std::size_t count = doc_.arraySize(framesPath);
	if (count == 0) {
		throw ConfigError(ConfigErrorKind::InvalidValue, framesPath);
	}
	for (std::size_t i = 0; i < count; ++i) {
		animation.frames.push_back(
			SheetCell(doc_, idx(framesPath, i)));
	}

	const std::string ticksPath = join(base, kDialogFrameTicks);
	animation.frameTicks = doc_.getInt(ticksPath);
	if (animation.frameTicks <= 0) {
		throw ConfigError(ConfigErrorKind::InvalidValue, ticksPath);
	}

	const std::string loopsPath = join(base, kDialogLoops);
	animation.loops = doc_.hasKey(loopsPath) && doc_.getBool(loopsPath);

	// Opcional: desaparecer al terminar (las Z del desmayo). Default
	// false: el aviso se queda informando.
	const std::string hidePath = join(base, kDialogHideAtEnd);
	animation.hideAtEnd = doc_.hasKey(hidePath) && doc_.getBool(hidePath);
	return animation;
}

DialogData DialogTomlReader::readDialog(const std::string& base) const {
	DialogData data;
	data.animation = readAnimation(join(base, kDialogAnimation));
	data.anchorOffset = readOffset(join(base, kDialogAnchorOffset));

	// Contenido adentro: OPCIONAL (hay diálogos cuyo elemento ya
	// viene en el último frame de la animación). Con contenido, su
	// corrección también es opcional (default: centrado).
	const std::string contentPath = join(base, kDialogContent);
	if (doc_.hasKey(contentPath)) {
		data.content = SpriteVisual(doc_, contentPath, kDialogAt);
		const std::string contentOffsetPath =
			join(contentPath, kDialogContentOffset);
		if (doc_.hasKey(contentOffsetPath)) {
			data.contentOffset = readOffset(contentOffsetPath);
		}
	}
	return data;
}

PixelPoint DialogTomlReader::readOffset(const std::string& key) const {
	// Offset en px: puede ser negativo (el diálogo va sobre la entidad).
	const std::array<int, 2> offset = doc_.getIntArray<2>(key);
	return PixelPoint{offset[0], offset[1]};
}

DialogCatalog DialogTomlReader::read() const {
	DialogCatalog catalog;
	for (const IndicationBinding& binding : indicationBindings_) {
		if (!binding.required && !doc_.hasKey(binding.tableKey)) {
			continue;
		}
		catalog.dialogs.emplace(binding.kind,
					readDialog(binding.tableKey));
	}
	return catalog;
}

}
