// Installs the services of the pgn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "pgn/CoreServices.hpp"
#include "pgn/generated/Pgn/Module.hpp"
#include "pgn/validation/PgnValidator.hpp"

namespace pgn {

void install_core_module(PgnCoreServices& services) {
  pgn::generated::Pgn::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pgn
