// Installs the services of the cayenne language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cayenne/CoreServices.hpp"
#include "cayenne/validation/CayenneValidator.hpp"
#include "cayenne/generated/Cayenne/Module.hpp"

namespace cayenne {

void install_core_module(CayenneCoreServices& services) {
  cayenne::generated::Cayenne::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cayenne
