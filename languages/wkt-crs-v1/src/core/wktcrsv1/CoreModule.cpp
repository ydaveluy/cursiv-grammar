// Installs the services of the wktcrsv1 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "wktcrsv1/CoreServices.hpp"
#include "wktcrsv1/validation/WktCrsV1Validator.hpp"
#include "wktcrsv1/generated/WktCrsV1/Module.hpp"

namespace wktcrsv1 {

void install_core_module(WktCrsV1CoreServices& services) {
  wktcrsv1::generated::WktCrsV1::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace wktcrsv1
