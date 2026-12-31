// Installs the services of the ebnf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ebnf/CoreServices.hpp"
#include "ebnf/generated/Ebnf/Module.hpp"
#include "ebnf/validation/EbnfValidator.hpp"

namespace ebnf {

void install_core_module(EbnfCoreServices& services) {
  ebnf::generated::Ebnf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ebnf
