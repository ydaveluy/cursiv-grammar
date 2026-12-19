// Installs the services of the caql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "caql/CoreServices.hpp"
#include "caql/generated/Caql/Module.hpp"
#include "caql/validation/CaqlValidator.hpp"

namespace caql {

void install_core_module(CaqlCoreServices& services) {
  caql::generated::Caql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace caql
