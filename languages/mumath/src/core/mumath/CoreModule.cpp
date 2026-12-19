// Installs the services of the mumath language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "mumath/CoreServices.hpp"
#include "mumath/generated/Mumath/Module.hpp"
#include "mumath/validation/MumathValidator.hpp"

namespace mumath {

void install_core_module(MumathCoreServices& services) {
  mumath::generated::Mumath::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace mumath
