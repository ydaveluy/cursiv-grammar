// Installs the services of the refal language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "refal/CoreServices.hpp"
#include "refal/generated/Refal/Module.hpp"
#include "refal/validation/RefalValidator.hpp"

namespace refal {

void install_core_module(RefalCoreServices& services) {
  refal::generated::Refal::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace refal
