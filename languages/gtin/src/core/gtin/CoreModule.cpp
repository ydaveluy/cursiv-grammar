// Installs the services of the gtin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "gtin/CoreServices.hpp"
#include "gtin/generated/Gtin/Module.hpp"
#include "gtin/validation/GtinValidator.hpp"

namespace gtin {

void install_core_module(GtinCoreServices& services) {
  gtin::generated::Gtin::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace gtin
