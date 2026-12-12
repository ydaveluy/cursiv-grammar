// Installs the services of the muparser language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "muparser/CoreServices.hpp"
#include "muparser/validation/MuparserValidator.hpp"
#include "muparser/generated/Muparser/Module.hpp"

namespace muparser {

void install_core_module(MuparserCoreServices& services) {
  muparser::generated::Muparser::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace muparser
