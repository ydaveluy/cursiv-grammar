// Installs the services of the abnf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "abnf/CoreServices.hpp"
#include "abnf/generated/Abnf/Module.hpp"
#include "abnf/validation/AbnfValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace abnf {

void install_core_module(AbnfCoreServices& services) {
  abnf::generated::Abnf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace abnf
