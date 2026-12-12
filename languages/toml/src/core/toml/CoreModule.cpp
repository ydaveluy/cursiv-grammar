// Installs the services of the toml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "toml/CoreServices.hpp"
#include "toml/validation/TomlValidator.hpp"
#include "toml/generated/Toml/Module.hpp"

namespace toml {

void install_core_module(TomlCoreServices& services) {
  toml::generated::Toml::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace toml
