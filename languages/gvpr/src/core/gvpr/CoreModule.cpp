// Installs the services of the gvpr language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "gvpr/CoreServices.hpp"
#include "gvpr/validation/GvprValidator.hpp"
#include "gvpr/generated/Gvpr/Module.hpp"

namespace gvpr {

void install_core_module(GvprCoreServices& services) {
  gvpr::generated::Gvpr::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace gvpr
