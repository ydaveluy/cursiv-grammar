// Installs the services of the zig language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "zig/CoreServices.hpp"
#include "zig/generated/Zig/Module.hpp"
#include "zig/validation/ZigValidator.hpp"

namespace zig {

void install_core_module(ZigCoreServices& services) {
  zig::generated::Zig::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace zig
