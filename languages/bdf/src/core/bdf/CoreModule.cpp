// Installs the services of the bdf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bdf/CoreServices.hpp"
#include "bdf/validation/BdfValidator.hpp"
#include "bdf/generated/Bdf/Module.hpp"

namespace bdf {

void install_core_module(BdfCoreServices& services) {
  bdf::generated::Bdf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bdf
