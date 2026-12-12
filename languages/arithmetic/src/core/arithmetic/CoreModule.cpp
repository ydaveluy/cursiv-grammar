// Installs the services of the arithmetic language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "arithmetic/CoreServices.hpp"
#include "arithmetic/validation/ArithmeticValidator.hpp"
#include "arithmetic/generated/Arithmetic/Module.hpp"

namespace arithmetic {

void install_core_module(ArithmeticCoreServices& services) {
  arithmetic::generated::Arithmetic::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace arithmetic
