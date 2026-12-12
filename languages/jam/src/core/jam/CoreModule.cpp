// Installs the services of the jam language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "jam/CoreServices.hpp"
#include "jam/validation/JamValidator.hpp"
#include "jam/generated/Jam/Module.hpp"

namespace jam {

void install_core_module(JamCoreServices& services) {
  jam::generated::Jam::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace jam
