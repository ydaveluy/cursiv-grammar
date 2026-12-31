// Installs the services of the php language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "php/CoreServices.hpp"
#include "php/generated/Php/Module.hpp"
#include "php/validation/PhpValidator.hpp"

namespace php {

void install_core_module(PhpCoreServices& services) {
  php::generated::Php::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace php
