// Installs the services of the databank language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "databank/CoreServices.hpp"
#include "databank/validation/DatabankValidator.hpp"
#include "databank/generated/Databank/Module.hpp"

namespace databank {

void install_core_module(DatabankCoreServices& services) {
  databank::generated::Databank::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace databank
