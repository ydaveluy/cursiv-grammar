// Installs the services of the elixir language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "elixir/CoreServices.hpp"
#include "elixir/generated/Elixir/Module.hpp"
#include "elixir/validation/ElixirValidator.hpp"

namespace elixir {

void install_core_module(ElixirCoreServices& services) {
  elixir::generated::Elixir::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace elixir
