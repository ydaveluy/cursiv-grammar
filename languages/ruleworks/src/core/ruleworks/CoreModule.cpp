// Installs the services of the ruleworks language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ruleworks/CoreServices.hpp"
#include "ruleworks/validation/RuleworksValidator.hpp"
#include "ruleworks/generated/Ruleworks/Module.hpp"

namespace ruleworks {

void install_core_module(RuleworksCoreServices& services) {
  ruleworks::generated::Ruleworks::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ruleworks
