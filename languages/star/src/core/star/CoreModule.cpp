// Installs the services of the star language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "star/CoreServices.hpp"
#include "star/generated/Star/Module.hpp"
#include "star/validation/StarValidator.hpp"

namespace star {

void install_core_module(StarCoreServices& services) {
  star::generated::Star::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace star
