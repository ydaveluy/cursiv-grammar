// Installs the services of the pf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pf/CoreServices.hpp"
#include "pf/validation/PfValidator.hpp"
#include "pf/generated/Pf/Module.hpp"

namespace pf {

void install_core_module(PfCoreServices& services) {
  pf::generated::Pf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pf
