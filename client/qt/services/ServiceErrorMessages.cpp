#include "ServiceErrorMessages.h"

ServiceErrorMessages::ServiceErrorMessages(): messages_() {
    messages_[ServiceError::Network] = "No se pudo conectar con el servidor.";
    messages_[ServiceError::InvalidCode] = "No hay ninguna partida con ese código.";
    messages_[ServiceError::GameFull] = "La partida está llena.";
    messages_[ServiceError::GameNameTaken] = "Ya existe una partida con ese nombre.";
    messages_[ServiceError::UsernameTaken] = "Ese usuario ya está conectado.";
    messages_[ServiceError::CharacterNameTaken] =
            "Ya hay un jugador con ese personaje en la partida.";
    messages_[ServiceError::SaveNotFound] = "La partida ya no existe.";
}

QString ServiceErrorMessages::textFor(ServiceError error, const QString& fallback) const {
    const auto entry = messages_.find(error);
    if (entry == messages_.end()) {
        return fallback;
    }
    return entry->second;
}
