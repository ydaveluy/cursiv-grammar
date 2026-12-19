// Installs the services of the fusiontables language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "fusiontables/CoreServices.hpp"
#include "fusiontables/generated/FusionTables/Module.hpp"
#include "fusiontables/validation/FusionTablesValidator.hpp"

namespace fusiontables {

void install_core_module(FusionTablesCoreServices& services) {
  fusiontables::generated::FusionTables::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace fusiontables
