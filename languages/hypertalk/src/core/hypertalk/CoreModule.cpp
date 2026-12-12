// Installs the services of the hypertalk language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "hypertalk/CoreServices.hpp"
#include "hypertalk/validation/HypertalkValidator.hpp"
#include "hypertalk/generated/Hypertalk/Module.hpp"

namespace hypertalk {

void install_core_module(HypertalkCoreServices& services) {
  hypertalk::generated::Hypertalk::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace hypertalk
