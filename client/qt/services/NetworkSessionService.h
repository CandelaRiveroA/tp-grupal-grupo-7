#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "common/common_match_request.h"
#include "common/common_socket.h"
#include "qt/services/LobbyRequest.h"
#include "qt/services/SessionService.h"

// Pedidos del lobby contra el servidor. Cada pedido usa su propia conexión:
// si el servidor la acepta, queda guardada para la partida (takeConnection).
class NetworkSessionService: public SessionService {
    Q_OBJECT

public:
    explicit NetworkSessionService(QObject* parent = nullptr);

    void createGame(const GameSelection& selection) override;
    void joinGame(const std::string& code, const std::string& username,
                  const std::string& characterName, const CharacterAppearance& appearance) override;
    void loadGame(const SaveSummary& save, const std::string& username) override;

    // Socket ya unido a la partida. Solo válido después de gameCreated/gameJoined/gameLoaded.
    std::optional<Socket> takeConnection();
    // Corta el pedido en vuelo y cierra la conexión guardada si el jugador
    // vuelve sin entrar a jugar. No espera al servidor.
    void discardConnection();

private:
    // Rechazos del servidor; un estado sin fila es un código inválido.
    std::map<LobbyStatus, ServiceError> lobbyErrors_;
    std::optional<Socket> connection_;
    // Último miembro: se destruye primero y corta el hilo antes que el resto.
    LobbyRequest request_;

    // loading: el pedido retoma una partida guardada y responde con gameLoaded().
    void sendRequest(const MatchRequest& request, bool loading = false);
    void runRequest(const MatchRequest& request, bool loading);
    ServiceError errorFor(LobbyStatus status, bool loading) const;
};
