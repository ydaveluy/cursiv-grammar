// Installs the services of the guido language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "guido/CoreServices.hpp"
#include "guido/generated/Guido/Module.hpp"
#include "guido/validation/GuidoValidator.hpp"

namespace guido {

void install_core_module(GuidoCoreServices& services) {
  guido::generated::Guido::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace guido
