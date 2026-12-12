// Installs the services of the pike language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pike/CoreServices.hpp"
#include "pike/validation/PikeValidator.hpp"
#include "pike/generated/Pike/Module.hpp"

namespace pike {

void install_core_module(PikeCoreServices& services) {
  pike::generated::Pike::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pike
