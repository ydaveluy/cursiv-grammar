// Installs the services of the srt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "srt/CoreServices.hpp"
#include "srt/generated/Srt/Module.hpp"
#include "srt/validation/SrtValidator.hpp"

namespace srt {

void install_core_module(SrtCoreServices& services) {
  srt::generated::Srt::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace srt
