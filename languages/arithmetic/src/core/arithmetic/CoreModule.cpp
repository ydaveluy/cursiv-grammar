// Installs the services of the arithmetic language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "arithmetic/CoreServices.hpp"
#include "arithmetic/generated/Arithmetic/Module.hpp"
#include "arithmetic/validation/ArithmeticValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace arithmetic {

void install_core_module(ArithmeticCoreServices& services) {
  arithmetic::generated::Arithmetic::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace arithmetic
