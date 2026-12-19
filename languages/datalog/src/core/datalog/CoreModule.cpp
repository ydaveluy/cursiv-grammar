// Installs the services of the datalog language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "datalog/CoreServices.hpp"
#include "datalog/generated/Datalog/Module.hpp"
#include "datalog/validation/DatalogValidator.hpp"

namespace datalog {

void install_core_module(DatalogCoreServices& services) {
  datalog::generated::Datalog::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace datalog
