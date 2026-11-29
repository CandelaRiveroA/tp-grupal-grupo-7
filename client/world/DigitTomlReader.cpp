#include "world/DigitTomlReader.h"

#include <array>
#include <string>

#include "world/ConfigError.h"
#include "world/DigitKeys.h"

namespace world {

using Kind = ConfigErrorKind;

DigitTomlReader::DigitTomlReader(const tomlcfg::TomlDocument& doc)
	: doc_(doc) {}

std::string DigitTomlReader::join(const std::string& base,
				  const std::string& key) const {
	return base + "." + key;
}

DigitCatalog DigitTomlReader::read() const {
	DigitCatalog catalog;

	catalog.sheetImage = doc_.getString(kDigitSheetImage);
	if (catalog.sheetImage.empty()) {
		throw ConfigError(Kind::InvalidValue, kDigitSheetImage);
	}

	const std::array<int, 2> cell = doc_.getIntArray<2>(kDigitSheetCell);
	catalog.cellWidth = cell[0];
	catalog.cellHeight = cell[1];
	if (catalog.cellWidth <= 0 || catalog.cellHeight <= 0) {
		throw ConfigError(Kind::InvalidValue, kDigitSheetCell);
	}

	// Cada dígito 0..9 es una subtabla [digit.<n>] con at = [col, row].
	for (int d = 0; d <= 9; ++d) {
		const std::string base = join(kDigit, std::to_string(d));
		catalog.digits[static_cast<std::size_t>(d)] =
			SheetCell(doc_, join(base, kDigitAt));
	}

	return catalog;
}

}  // namespace world
