// Installs the services of the gql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "gql/CoreServices.hpp"
#include "gql/validation/GqlValidator.hpp"
#include "gql/generated/Gql/Module.hpp"

namespace gql {

void install_core_module(GqlCoreServices& services) {
  gql::generated::Gql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace gql
