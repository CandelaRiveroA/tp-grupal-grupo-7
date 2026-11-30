#pragma once

#include <cstdint>
#include <string>

#include "qt/services/LobbyRequest.h"
#include "qt/services/SaveService.h"

// Partidas guardadas del usuario, pedidas al servidor. El servidor todavía no
// borra guardados: canDelete() es falso y deleteSave() siempre falla.
class NetworkSaveService: public SaveService {
    Q_OBJECT

public:
    explicit NetworkSaveService(QObject* parent = nullptr);

    void requestSaves(const std::string& username) override;
    void deleteSave(std::uint32_t saveId) override;
    // Corta el pedido en vuelo sin esperar al servidor; no responde.
    void cancelPending() override;
    bool canDelete() const override;

private:
    LobbyRequest request_;

    void fetchSaves(const std::string& username);
};
