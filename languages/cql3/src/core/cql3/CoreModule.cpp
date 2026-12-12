// Installs the services of the cql3 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cql3/CoreServices.hpp"
#include "cql3/validation/Cql3Validator.hpp"
#include "cql3/generated/Cql3/Module.hpp"

namespace cql3 {

void install_core_module(Cql3CoreServices& services) {
  cql3::generated::Cql3::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cql3
