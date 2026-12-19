// Installs the services of the clif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "clif/CoreServices.hpp"
#include "clif/generated/Clif/Module.hpp"
#include "clif/validation/ClifValidator.hpp"

namespace clif {

void install_core_module(ClifCoreServices& services) {
  clif::generated::Clif::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace clif
