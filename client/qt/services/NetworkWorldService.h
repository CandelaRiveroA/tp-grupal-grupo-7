#pragma once

#include <QObject>
#include <mutex>
#include <thread>
#include <vector>

#include "common/model/draft/WorldSummary.h"
#include "qt/services/ServiceError.h"

// Mundos disponibles. El pedido es asíncrono: requestWorlds() dispara y el
// resultado llega por worldsReady() o worldsFailed().
class NetworkWorldService: public QObject {
    Q_OBJECT

public:
    explicit NetworkWorldService(QObject* parent = nullptr);
    ~NetworkWorldService() override;

    void requestWorlds();
    std::vector<WorldSummary> worlds() const;

signals:
    void worldsReady(std::vector<WorldSummary> worlds);
    void worldsFailed(ServiceError error);

private:
    mutable std::mutex worldsMutex_;
    std::vector<WorldSummary> worlds_;
    std::thread worker_;

    void fetchWorlds();
};
