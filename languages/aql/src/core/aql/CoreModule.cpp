// Installs the services of the aql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "aql/CoreServices.hpp"
#include "aql/generated/Aql/Module.hpp"
#include "aql/validation/AqlValidator.hpp"

namespace aql {

void install_core_module(AqlCoreServices& services) {
  aql::generated::Aql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace aql
