// Installs the services of the janus language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "janus/CoreServices.hpp"
#include "janus/generated/Janus/Module.hpp"
#include "janus/references/JanusScopeProvider.hpp"
#include "janus/validation/JanusValidator.hpp"

namespace janus {

void install_core_module(JanusCoreServices& services) {
  janus::generated::Janus::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<JanusScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace janus
