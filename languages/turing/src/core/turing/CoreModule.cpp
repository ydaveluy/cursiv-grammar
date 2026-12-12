// Installs the services of the turing language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "turing/CoreServices.hpp"
#include "turing/validation/TuringValidator.hpp"
#include "turing/generated/Turing/Module.hpp"

namespace turing {

void install_core_module(TuringCoreServices& services) {
  turing::generated::Turing::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace turing
