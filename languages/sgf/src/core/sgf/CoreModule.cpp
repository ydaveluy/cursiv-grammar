// Installs the services of the sgf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sgf/CoreServices.hpp"
#include "sgf/generated/Sgf/Module.hpp"
#include "sgf/validation/SgfValidator.hpp"

namespace sgf {

void install_core_module(SgfCoreServices& services) {
  sgf::generated::Sgf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sgf
