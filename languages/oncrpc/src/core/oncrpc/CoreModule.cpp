// Installs the services of the oncrpc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "oncrpc/CoreServices.hpp"
#include "oncrpc/generated/Oncrpc/Module.hpp"
#include "oncrpc/validation/OncrpcValidator.hpp"

namespace oncrpc {

void install_core_module(OncrpcCoreServices& services) {
  oncrpc::generated::Oncrpc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace oncrpc
