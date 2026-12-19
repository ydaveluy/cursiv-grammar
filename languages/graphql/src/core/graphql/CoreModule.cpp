// Installs the services of the graphql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "graphql/CoreServices.hpp"
#include "graphql/generated/Graphql/Module.hpp"
#include "graphql/validation/GraphqlValidator.hpp"

namespace graphql {

void install_core_module(GraphqlCoreServices& services) {
  graphql::generated::Graphql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace graphql
