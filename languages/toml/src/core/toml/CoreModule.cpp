// Installs the services of the toml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "toml/CoreServices.hpp"
#include "toml/generated/Toml/Module.hpp"
#include "toml/validation/TomlValidator.hpp"

namespace toml {

void install_core_module(TomlCoreServices& services) {
  toml::generated::Toml::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace toml
