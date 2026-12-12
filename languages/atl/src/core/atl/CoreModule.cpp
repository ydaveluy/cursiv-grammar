// Installs the services of the atl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "atl/CoreServices.hpp"
#include "atl/validation/AtlValidator.hpp"
#include "atl/generated/Atl/Module.hpp"

namespace atl {

void install_core_module(AtlCoreServices& services) {
  atl::generated::Atl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace atl
