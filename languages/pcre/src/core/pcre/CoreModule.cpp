// Installs the services of the pcre language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "pcre/CoreServices.hpp"
#include "pcre/generated/Pcre/Module.hpp"
#include "pcre/references/PcreScopeComputation.hpp"
#include "pcre/validation/PcreValidator.hpp"

namespace pcre {

void install_core_module(PcreCoreServices& services) {
  pcre::generated::Pcre::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<PcreScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pcre
