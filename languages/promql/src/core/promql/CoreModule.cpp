// Installs the services of the promql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "promql/CoreServices.hpp"
#include "promql/validation/PromqlValidator.hpp"
#include "promql/generated/Promql/Module.hpp"

namespace promql {

void install_core_module(PromqlCoreServices& services) {
  promql::generated::Promql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace promql
