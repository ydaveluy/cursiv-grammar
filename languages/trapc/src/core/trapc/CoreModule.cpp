// Installs the services of the trapc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "trapc/CoreServices.hpp"
#include "trapc/validation/TrapcValidator.hpp"
#include "trapc/generated/Trapc/Module.hpp"

namespace trapc {

void install_core_module(TrapcCoreServices& services) {
  trapc::generated::Trapc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace trapc
