// Installs the services of the wkt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "wkt/CoreServices.hpp"
#include "wkt/validation/WktValidator.hpp"
#include "wkt/generated/Wkt/Module.hpp"

namespace wkt {

void install_core_module(WktCoreServices& services) {
  wkt::generated::Wkt::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace wkt
