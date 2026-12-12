// Installs the services of the lark language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "lark/CoreServices.hpp"
#include "lark/validation/LarkValidator.hpp"
#include "lark/generated/Lark/Module.hpp"

namespace lark {

void install_core_module(LarkCoreServices& services) {
  lark::generated::Lark::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace lark
