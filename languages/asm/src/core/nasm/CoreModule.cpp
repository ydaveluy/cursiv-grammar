// Installs the services of the nasm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "nasm/CoreServices.hpp"
#include "nasm/generated/Nasm/Module.hpp"
#include "nasm/validation/NasmValidator.hpp"

namespace nasm {

void install_core_module(NasmCoreServices& services) {
  nasm::generated::Nasm::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace nasm
