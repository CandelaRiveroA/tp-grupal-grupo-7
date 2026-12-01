#include "world_model/FormatError.h"

#include <map>
#include <string>
#include <utility>

namespace worldmodel {

FormatError::FormatError(FormatErrorKind kind, std::string path):
        kind_(kind), path_(std::move(path)) {}

FormatError::FormatError(const tomlcfg::TomlError& error):
        kind_(FormatErrorKind::UnreadableInput),
        path_(error.path()),
        tomlKindMap_{
                {tomlcfg::TomlErrorKind::MissingKey, FormatErrorKind::MissingStructure},
                {tomlcfg::TomlErrorKind::WrongType, FormatErrorKind::WrongType},
                {tomlcfg::TomlErrorKind::ParseError, FormatErrorKind::UnreadableInput},
        } {
    kind_ = kindFor(error.kind());
}

FormatErrorKind FormatError::kind() const { return kind_; }

const std::string& FormatError::path() const { return path_; }

const char* FormatError::what() const noexcept { return path_.c_str(); }

FormatErrorKind FormatError::kindFor(tomlcfg::TomlErrorKind tomlKind) const {
    const auto it = tomlKindMap_.find(tomlKind);
    return it != tomlKindMap_.end() ? it->second : FormatErrorKind::UnreadableInput;
}

}  // namespace worldmodel
