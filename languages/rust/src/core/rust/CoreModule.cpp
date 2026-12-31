// Installs the services of the rust language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rust/CoreServices.hpp"
#include "rust/generated/Rust/Module.hpp"
#include "rust/validation/RustValidator.hpp"

namespace rust {

void install_core_module(RustCoreServices& services) {
  rust::generated::Rust::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rust
