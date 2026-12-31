// Installs the services of the javadoc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "javadoc/CoreServices.hpp"
#include "javadoc/generated/Javadoc/Module.hpp"
#include "javadoc/validation/JavadocValidator.hpp"

namespace javadoc {

void install_core_module(JavadocCoreServices& services) {
  javadoc::generated::Javadoc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace javadoc
