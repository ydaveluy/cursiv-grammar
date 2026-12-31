// Installs the services of the rfc1960 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rfc1960/CoreServices.hpp"
#include "rfc1960/generated/Rfc1960/Module.hpp"
#include "rfc1960/validation/Rfc1960Validator.hpp"

namespace rfc1960 {

void install_core_module(Rfc1960CoreServices& services) {
  rfc1960::generated::Rfc1960::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rfc1960
