// Installs the services of the powerbuilderdw language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "powerbuilderdw/CoreServices.hpp"
#include "powerbuilderdw/generated/Powerbuilderdw/Module.hpp"
#include "powerbuilderdw/validation/PowerbuilderdwValidator.hpp"

namespace powerbuilderdw {

void install_core_module(PowerbuilderdwCoreServices& services) {
  powerbuilderdw::generated::Powerbuilderdw::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace powerbuilderdw
