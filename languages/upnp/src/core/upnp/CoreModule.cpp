// Installs the services of the upnp language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "upnp/CoreServices.hpp"
#include "upnp/generated/Upnp/Module.hpp"
#include "upnp/validation/UpnpValidator.hpp"

namespace upnp {

void install_core_module(UpnpCoreServices& services) {
  upnp::generated::Upnp::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace upnp
