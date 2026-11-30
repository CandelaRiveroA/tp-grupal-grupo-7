#pragma once

#include <QObject>
#include <vector>

#include "common/model/draft/WorldSummary.h"
#include "qt/services/LobbyRequest.h"
#include "qt/services/ServiceError.h"

// Mundos disponibles. El pedido es asíncrono: requestWorlds() dispara y el
// resultado llega por worldsReady() o worldsFailed().
class NetworkWorldService: public QObject {
    Q_OBJECT

public:
    explicit NetworkWorldService(QObject* parent = nullptr);

    void requestWorlds();
    // Corta el pedido en vuelo sin esperar al servidor; no responde.
    void cancel();

signals:
    void worldsReady(std::vector<WorldSummary> worlds);
    void worldsFailed(ServiceError error);

private:
    LobbyRequest request_;

    void fetchWorlds();
};
