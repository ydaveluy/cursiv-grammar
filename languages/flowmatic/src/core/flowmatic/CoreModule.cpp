// Installs the services of the flowmatic language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "flowmatic/CoreServices.hpp"
#include "flowmatic/generated/Flowmatic/Module.hpp"
#include "flowmatic/validation/FlowmaticValidator.hpp"

namespace flowmatic {

void install_core_module(FlowmaticCoreServices& services) {
  flowmatic::generated::Flowmatic::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace flowmatic
