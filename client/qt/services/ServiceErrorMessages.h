#pragma once

#include <QString>
#include <map>

#include "qt/services/ServiceError.h"

// Traduce errores de servicio del lobby a textos para la UI en un único lugar.
class ServiceErrorMessages {
public:
    ServiceErrorMessages();

    QString textFor(ServiceError error, const QString& fallback) const;

private:
    std::map<ServiceError, QString> messages_;
};
