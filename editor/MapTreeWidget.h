#pragma once

#include <QWidget>
#include <string>

class EditorUiConfig;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace worldmodel {
class MapRules;
struct World;
}  // namespace worldmodel

class MapTreeWidget: public QWidget {
    Q_OBJECT
public:
    MapTreeWidget(const worldmodel::MapRules& rules, const EditorUiConfig& uiConfig,
                  QWidget* parent = nullptr);

    void setExtraMaps(const worldmodel::World& world);
    void selectMap(const std::string& mapId);

signals:
    void mapSelected(const std::string& mapId);
    void addExtraMapRequested();
    void removeExtraMapRequested();
    void changeScenarioRequested();

private:
    void addLeaf(QTreeWidgetItem* group, const std::string& id);
    void populateInteriors(const worldmodel::World* world);

    const worldmodel::MapRules& rules_;
    QTreeWidget* tree_ = nullptr;
    QTreeWidgetItem* interiorsItem_ = nullptr;
    QTreeWidgetItem* extrasItem_ = nullptr;
    QPushButton* addButton_ = nullptr;
    QPushButton* removeButton_ = nullptr;
    QPushButton* changeScenarioButton_ = nullptr;
};
