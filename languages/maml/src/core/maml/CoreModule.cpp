// Installs the services of the maml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "maml/CoreServices.hpp"
#include "maml/generated/Maml/Module.hpp"
#include "maml/validation/MamlValidator.hpp"

namespace maml {

void install_core_module(MamlCoreServices& services) {
  maml::generated::Maml::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace maml
