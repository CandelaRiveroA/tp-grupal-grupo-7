#pragma once

#include <QString>
#include <QWidget>
#include <string>
#include <vector>

#include "world_model/ValidationIssue.h"

class QLabel;
class QListWidget;

// Contenido (sin marco) con los problemas de validacion; un item por ValidationIssue.
class ValidationPanel: public QWidget {
    Q_OBJECT
public:
    explicit ValidationPanel(const QString& iconPath, QWidget* parent = nullptr);

    void showIssues(const std::vector<worldmodel::ValidationIssue>& issues);

signals:
    void mapSelected(const std::string& mapId);

private:
    QLabel* status_ = nullptr;
    QListWidget* issues_ = nullptr;
};
