// Installs the services of the cql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cql/CoreServices.hpp"
#include "cql/validation/CqlValidator.hpp"
#include "cql/generated/Cql/Module.hpp"

namespace cql {

void install_core_module(CqlCoreServices& services) {
  cql::generated::Cql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cql
