#include "MapTreeWidget.h"

#include <QIcon>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <ranges>
#include <string>
#include <vector>

#include "world_model/Constants.h"
#include "world_model/MapRules.h"
#include "world_model/World.h"

#include "EditorUiConfig.h"

MapTreeWidget::MapTreeWidget(const worldmodel::MapRules& rules, const EditorUiConfig& uiConfig,
                             QWidget* parent):
        QWidget(parent), rules_(rules) {
    const EditorUiLayout::Tree& spec = uiConfig.layout().tree;
    tree_ = new QTreeWidget(this);
    tree_->setObjectName("mapTree");
    tree_->setHeaderHidden(true);
    const auto addGroup = [this](const LabeledIcon& title, const std::vector<std::string>& ids) {
        auto* group = new QTreeWidgetItem(tree_, {title.label});
        group->setIcon(0, QIcon(title.icon));
        for (const std::string& id: ids) {
            addLeaf(group, id);
        }
        return group;
    };
    addGroup(spec.exteriors, rules_.exteriorIds());
    interiorsItem_ = addGroup(spec.interiors, {});
    populateInteriors(nullptr);

    std::vector<std::string> dungeons;
    for (int level = 1; level <= worldmodel::kDungeonLevels; ++level) {
        dungeons.push_back(rules_.dungeonId(level));
    }
    addGroup(spec.dungeons, dungeons);
    extrasItem_ = addGroup(spec.extras, {});
    tree_->expandAll();

    addButton_ = new QPushButton("+ Agregar mapa extra...", this);
    addButton_->setObjectName("addMapButton");
    removeButton_ = new QPushButton("Eliminar mapa extra", this);
    removeButton_->setObjectName("editorButton");
    removeButton_->setEnabled(false);
    changeScenarioButton_ = new QPushButton("Cambiar escenario base...", this);
    changeScenarioButton_->setObjectName("editorButton");

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(tree_);
    layout->addWidget(addButton_);
    layout->addWidget(removeButton_);
    layout->addWidget(changeScenarioButton_);

    connect(addButton_, &QPushButton::clicked, this, &MapTreeWidget::addExtraMapRequested);
    connect(removeButton_, &QPushButton::clicked, this, &MapTreeWidget::removeExtraMapRequested);
    connect(changeScenarioButton_, &QPushButton::clicked, this,
            &MapTreeWidget::changeScenarioRequested);
    connect(tree_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {
        if (item->parent() != nullptr) {
            emit mapSelected(item->text(0).toStdString());
        }
    });
}

void MapTreeWidget::addLeaf(QTreeWidgetItem* group, const std::string& id) {
    new QTreeWidgetItem(group, {QString::fromStdString(id)});
}

void MapTreeWidget::populateInteriors(const worldmodel::World* world) {
    qDeleteAll(interiorsItem_->takeChildren());
    if (world == nullptr) {
        addLeaf(interiorsItem_, rules_.cabinId(worldmodel::kMinPlayers));
    } else {
        for (int k = worldmodel::kMinPlayers; k <= worldmodel::kMaxPlayers; ++k) {
            const std::string id = rules_.cabinId(k);
            if (world->maps.contains(id)) {
                addLeaf(interiorsItem_, id);
            }
        }
    }
    for (const std::string& id: rules_.fixedInteriorIds()) {
        addLeaf(interiorsItem_, id);
    }
}

void MapTreeWidget::setExtraMaps(const worldmodel::World& world) {
    populateInteriors(&world);
    qDeleteAll(extrasItem_->takeChildren());
    for (const std::string& id: std::views::keys(world.maps)) {
        if (rules_.find(id) == nullptr) {
            addLeaf(extrasItem_, id);
        }
    }
}

void MapTreeWidget::selectMap(const std::string& mapId) {
    const QList<QTreeWidgetItem*> matches = tree_->findItems(
            QString::fromStdString(mapId), Qt::MatchExactly | Qt::MatchRecursive, 0);
    QTreeWidgetItem* item = matches.isEmpty() ? nullptr : matches.first();
    if (item != nullptr) {
        tree_->setCurrentItem(item, 0);
    }
    removeButton_->setEnabled(item != nullptr && item->parent() == extrasItem_);
}
