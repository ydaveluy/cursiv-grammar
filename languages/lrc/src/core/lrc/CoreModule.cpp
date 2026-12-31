// Installs the services of the lrc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lrc/CoreServices.hpp"
#include "lrc/generated/Lrc/Module.hpp"
#include "lrc/validation/LrcValidator.hpp"

namespace lrc {

void install_core_module(LrcCoreServices& services) {
  lrc::generated::Lrc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lrc
