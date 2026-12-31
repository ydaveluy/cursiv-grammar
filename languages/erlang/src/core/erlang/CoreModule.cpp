// Installs the services of the erlang language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "erlang/CoreServices.hpp"
#include "erlang/generated/Erlang/Module.hpp"
#include "erlang/validation/ErlangValidator.hpp"

namespace erlang {

void install_core_module(ErlangCoreServices& services) {
  erlang::generated::Erlang::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace erlang
