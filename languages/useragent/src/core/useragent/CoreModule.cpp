// Installs the services of the useragent language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "useragent/CoreServices.hpp"
#include "useragent/generated/Useragent/Module.hpp"
#include "useragent/validation/UseragentValidator.hpp"

namespace useragent {

void install_core_module(UseragentCoreServices& services) {
  useragent::generated::Useragent::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace useragent
