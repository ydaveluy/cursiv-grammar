// Installs the services of the calculator language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "calculator/CoreServices.hpp"
#include "calculator/generated/Calculator/Module.hpp"
#include "calculator/validation/CalculatorValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace calculator {

void install_core_module(CalculatorCoreServices& services) {
  calculator::generated::Calculator::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace calculator
