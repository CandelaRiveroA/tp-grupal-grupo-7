#pragma once

#include <QString>

#include "world_model/WorldVocabulary.h"

class EditorUiConfig;

namespace worldmodel {
struct Scenario;
}

// Unico dueno del texto con que se lista un escenario ("id (tipo)") en los selectores.
class ScenarioLabeler {
public:
    explicit ScenarioLabeler(const EditorUiConfig& uiConfig);

    QString label(const worldmodel::Scenario& scenario) const;

private:
    const EditorUiConfig& uiConfig_;
    worldmodel::WorldVocabulary vocabulary_;
};
