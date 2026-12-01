#include "world_model/ScenarioLibrary.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "world_model/FormatError.h"

namespace worldmodel {

void ScenarioLibrary::add(Scenario scenario) {
    if (scenario.id.empty() || find(scenario.id) != nullptr) {
        throw FormatError(FormatErrorKind::InvalidValue, "scenario");
    }
    scenarios_.push_back(std::move(scenario));
}

const Scenario* ScenarioLibrary::find(const std::string& id) const {
    const auto it = std::find_if(scenarios_.begin(), scenarios_.end(),
                                 [&](const Scenario& scenario) { return scenario.id == id; });
    return it != scenarios_.end() ? &(*it) : nullptr;
}

const std::vector<Scenario>& ScenarioLibrary::all() const { return scenarios_; }

std::vector<const Scenario*> ScenarioLibrary::byKind(MapKind kind) const {
    std::vector<const Scenario*> matching;
    for (const Scenario& scenario: scenarios_) {
        if (scenario.kind == kind) {
            matching.push_back(&scenario);
        }
    }
    return matching;
}

}  // namespace worldmodel
