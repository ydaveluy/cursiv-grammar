// Installs the services of the ltl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ltl/CoreServices.hpp"
#include "ltl/validation/LtlValidator.hpp"
#include "ltl/generated/Ltl/Module.hpp"

namespace ltl {

void install_core_module(LtlCoreServices& services) {
  ltl::generated::Ltl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ltl
