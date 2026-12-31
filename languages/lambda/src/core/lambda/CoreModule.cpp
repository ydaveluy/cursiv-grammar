// Installs the services of the lambda language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lambda/CoreServices.hpp"
#include "lambda/generated/Lambda/Module.hpp"
#include "lambda/validation/LambdaValidator.hpp"

namespace lambda {

void install_core_module(LambdaCoreServices& services) {
  lambda::generated::Lambda::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lambda
