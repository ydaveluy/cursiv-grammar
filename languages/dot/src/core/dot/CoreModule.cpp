// Installs the services of the dot language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "dot/CoreServices.hpp"
#include "dot/validation/DotValidator.hpp"
#include "dot/generated/Dot/Module.hpp"

namespace dot {

void install_core_module(DotCoreServices& services) {
  dot::generated::Dot::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace dot
