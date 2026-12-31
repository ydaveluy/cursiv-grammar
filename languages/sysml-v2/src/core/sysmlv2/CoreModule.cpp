// Installs the services of the sysmlv2 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sysmlv2/CoreServices.hpp"
#include "sysmlv2/generated/SysmlV2/Module.hpp"
#include "sysmlv2/validation/SysmlV2Validator.hpp"

namespace sysmlv2 {

void install_core_module(SysmlV2CoreServices& services) {
  sysmlv2::generated::SysmlV2::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sysmlv2
