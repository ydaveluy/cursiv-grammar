// Installs the services of the snobol language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "snobol/CoreServices.hpp"
#include "snobol/validation/SnobolValidator.hpp"
#include "snobol/generated/Snobol/Module.hpp"

namespace snobol {

void install_core_module(SnobolCoreServices& services) {
  snobol::generated::Snobol::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace snobol
