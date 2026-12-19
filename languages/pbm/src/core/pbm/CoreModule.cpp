// Installs the services of the pbm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pbm/CoreServices.hpp"
#include "pbm/generated/Pbm/Module.hpp"
#include "pbm/validation/PbmValidator.hpp"

namespace pbm {

void install_core_module(PbmCoreServices& services) {
  pbm::generated::Pbm::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pbm
