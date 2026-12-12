// Installs the services of the pegen language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pegen/CoreServices.hpp"
#include "pegen/validation/PegenValidator.hpp"
#include "pegen/generated/Pegen/Module.hpp"

namespace pegen {

void install_core_module(PegenCoreServices& services) {
  pegen::generated::Pegen::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pegen
