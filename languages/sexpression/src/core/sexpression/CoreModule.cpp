// Installs the services of the sexpression language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sexpression/CoreServices.hpp"
#include "sexpression/generated/Sexpression/Module.hpp"
#include "sexpression/validation/SexpressionValidator.hpp"

namespace sexpression {

void install_core_module(SexpressionCoreServices& services) {
  sexpression::generated::Sexpression::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sexpression
