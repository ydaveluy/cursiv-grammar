// Installs the services of the plucid language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "plucid/CoreServices.hpp"
#include "plucid/generated/Plucid/Module.hpp"
#include "plucid/validation/PlucidValidator.hpp"

namespace plucid {

void install_core_module(PlucidCoreServices& services) {
  plucid::generated::Plucid::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace plucid
