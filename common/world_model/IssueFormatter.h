#pragma once

#include <map>
#include <string>

#include "world_model/ValidationIssue.h"

namespace worldmodel {

// Formatea un ValidationIssue para mostrar al usuario.
class IssueFormatter {
public:
    IssueFormatter();

    std::string format(const ValidationIssue& issue) const;

private:
    std::string descriptionOf(IssueCode code) const;

    std::map<IssueCode, std::string> descriptions_;
};

}  // namespace worldmodel
