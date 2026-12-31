// Installs the services of the capnproto language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "capnproto/CoreServices.hpp"
#include "capnproto/generated/Capnproto/Module.hpp"
#include "capnproto/validation/CapnprotoValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace capnproto {

void install_core_module(CapnprotoCoreServices& services) {
  capnproto::generated::Capnproto::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace capnproto
