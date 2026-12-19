// Installs the services of the awk language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "awk/CoreServices.hpp"
#include "awk/generated/Awk/Module.hpp"
#include "awk/validation/AwkValidator.hpp"

namespace awk {

void install_core_module(AwkCoreServices& services) {
  awk::generated::Awk::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace awk
