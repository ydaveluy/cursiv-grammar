// Installs the services of the bnf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bnf/CoreServices.hpp"
#include "bnf/generated/Bnf/Module.hpp"
#include "bnf/validation/BnfValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace bnf {

void install_core_module(BnfCoreServices& services) {
  bnf::generated::Bnf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace bnf
