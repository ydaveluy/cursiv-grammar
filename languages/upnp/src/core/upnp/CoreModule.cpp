// Installs the services of the upnp language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "upnp/CoreServices.hpp"
#include "upnp/generated/Upnp/Module.hpp"
#include "upnp/validation/UpnpValidator.hpp"

namespace upnp {

void install_core_module(UpnpCoreServices& services) {
  upnp::generated::Upnp::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace upnp
