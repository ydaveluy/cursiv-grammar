// Installs the services of the prolog language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "prolog/CoreServices.hpp"
#include "prolog/validation/PrologValidator.hpp"
#include "prolog/generated/Prolog/Module.hpp"

namespace prolog {

void install_core_module(PrologCoreServices& services) {
  prolog::generated::Prolog::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace prolog
