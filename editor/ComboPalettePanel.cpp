#include "ComboPalettePanel.h"

#include <QComboBox>
#include <QListWidgetItem>
#include <QVBoxLayout>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

#include "EditorUiConfig.h"

ComboPalettePanel::ComboPalettePanel(const QString& listObjectName, const EditorUiConfig& uiConfig,
                                     QWidget* parent):
        QWidget(parent) {
    const EditorUiLayout::Palette& metrics = uiConfig.layout().palette;
    combo_ = new QComboBox(this);
    combo_->setObjectName("editorCombo");

    list_ = new PaletteListWidget(listObjectName, metrics, this);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(metrics.margins);
    layout->addWidget(combo_);
    layout->addWidget(list_, 1);

    connect(list_, &QListWidget::itemClicked, this, &ComboPalettePanel::onItemClicked);
}

QComboBox* ComboPalettePanel::combo() const { return combo_; }

void ComboPalettePanel::setCards(const std::vector<PaletteListWidget::Card>& cards) {
    picks_.clear();
    std::transform(cards.begin(), cards.end(), std::back_inserter(picks_),
                   [](const PaletteListWidget::Card& card) { return card.onPick; });
    list_->setCards(cards);
}

void ComboPalettePanel::clearSelection() {
    list_->clearSelection();
    list_->setCurrentItem(nullptr);
}

void ComboPalettePanel::onItemClicked(QListWidgetItem* item) {
    const int row = list_->row(item);
    if (row >= 0 && static_cast<std::size_t>(row) < picks_.size() &&
        picks_[static_cast<std::size_t>(row)]) {
        picks_[static_cast<std::size_t>(row)]();
    }
}
