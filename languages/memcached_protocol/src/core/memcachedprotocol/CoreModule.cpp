// Installs the services of the memcachedprotocol language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "memcachedprotocol/CoreServices.hpp"
#include "memcachedprotocol/generated/MemcachedProtocol/Module.hpp"
#include "memcachedprotocol/validation/MemcachedProtocolValidator.hpp"

namespace memcachedprotocol {

void install_core_module(MemcachedProtocolCoreServices& services) {
  memcachedprotocol::generated::MemcachedProtocol::installGeneratedModule(
      services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace memcachedprotocol
