#include "ScenarioLabeler.h"

#include "world_model/Scenario.h"

#include "EditorUiConfig.h"

ScenarioLabeler::ScenarioLabeler(const EditorUiConfig& uiConfig): uiConfig_(uiConfig) {}

QString ScenarioLabeler::label(const worldmodel::Scenario& scenario) const {
    return uiConfig_.text(UiText::ScenarioLabel,
                          {QString::fromStdString(scenario.id),
                           QString::fromStdString(vocabulary_.toText(scenario.kind))});
}
