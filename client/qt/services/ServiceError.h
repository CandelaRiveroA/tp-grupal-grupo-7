#pragma once

enum class ServiceError {
    Network,
    InvalidCode,
    GameFull,
    GameNameTaken,
    UsernameTaken,
    CharacterNameTaken,
    SaveNotFound,
};
