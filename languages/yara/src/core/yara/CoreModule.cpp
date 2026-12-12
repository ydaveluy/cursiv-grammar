// Installs the services of the yara language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "yara/CoreServices.hpp"
#include "yara/validation/YaraValidator.hpp"
#include "yara/generated/Yara/Module.hpp"

namespace yara {

void install_core_module(YaraCoreServices& services) {
  yara::generated::Yara::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace yara
