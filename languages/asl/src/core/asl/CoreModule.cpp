// Installs the services of the asl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "asl/CoreServices.hpp"
#include "asl/generated/Asl/Module.hpp"
#include "asl/validation/AslValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace asl {

void install_core_module(AslCoreServices& services) {
  asl::generated::Asl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace asl
