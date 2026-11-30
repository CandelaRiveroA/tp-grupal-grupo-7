#include "ValidationPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QStyle>
#include <QVBoxLayout>
#include <vector>

#include "world_model/IssueFormatter.h"

ValidationPanel::ValidationPanel(const QString& iconPath, QWidget* parent): QWidget(parent) {
    auto* icon = new QLabel(this);
    icon->setPixmap(QPixmap(iconPath));
    status_ = new QLabel(this);
    status_->setObjectName("validationStatus");
    issues_ = new QListWidget(this);
    issues_->setObjectName("issueList");
    issues_->setWordWrap(true);

    auto* header = new QHBoxLayout;
    header->addWidget(icon);
    header->addWidget(status_, 1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(header);
    layout->addWidget(issues_);

    connect(issues_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        emit mapSelected(item->data(Qt::UserRole).toString().toStdString());
    });
}

void ValidationPanel::showIssues(const std::vector<worldmodel::ValidationIssue>& issues) {
    issues_->clear();
    const bool valid = issues.empty();
    status_->setProperty("valid", valid);
    status_->style()->unpolish(status_);
    status_->style()->polish(status_);
    if (valid) {
        status_->setText("Mundo valido (0 errores)");
        return;
    }
    status_->setText(QString::number(issues.size()) + " problemas encontrados");
    const worldmodel::IssueFormatter formatter;
    for (const worldmodel::ValidationIssue& issue: issues) {
        auto* item = new QListWidgetItem(QString::fromStdString(formatter.format(issue)));
        item->setData(Qt::UserRole, QString::fromStdString(issue.mapId));
        issues_->addItem(item);
    }
}
