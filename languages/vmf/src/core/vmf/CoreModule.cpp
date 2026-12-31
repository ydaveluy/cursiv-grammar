// Installs the services of the vmf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "vmf/CoreServices.hpp"
#include "vmf/generated/Vmf/Module.hpp"
#include "vmf/validation/VmfValidator.hpp"

namespace vmf {

void install_core_module(VmfCoreServices& services) {
  vmf::generated::Vmf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace vmf
