// Installs the services of the spl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "spl/CoreServices.hpp"
#include "spl/generated/Spl/Module.hpp"
#include "spl/validation/SplValidator.hpp"

namespace spl {

void install_core_module(SplCoreServices& services) {
  spl::generated::Spl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace spl
