// Installs the services of the pest language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pest/CoreServices.hpp"
#include "pest/validation/PestValidator.hpp"
#include "pest/generated/Pest/Module.hpp"

namespace pest {

void install_core_module(PestCoreServices& services) {
  pest::generated::Pest::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pest
