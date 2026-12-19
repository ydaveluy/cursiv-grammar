// Installs the services of the ttm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ttm/CoreServices.hpp"
#include "ttm/generated/Ttm/Module.hpp"
#include "ttm/validation/TtmValidator.hpp"

namespace ttm {

void install_core_module(TtmCoreServices& services) {
  ttm::generated::Ttm::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ttm
