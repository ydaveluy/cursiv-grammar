// Installs the services of the calculator language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "calculator/CoreServices.hpp"
#include "calculator/validation/CalculatorValidator.hpp"
#include "calculator/generated/Calculator/Module.hpp"

namespace calculator {

void install_core_module(CalculatorCoreServices& services) {
  calculator::generated::Calculator::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace calculator
