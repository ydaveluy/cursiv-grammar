// Installs the services of the lolcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "lolcode/CoreServices.hpp"
#include "lolcode/generated/Lolcode/Module.hpp"
#include "lolcode/validation/LolcodeValidator.hpp"

namespace lolcode {

void install_core_module(LolcodeCoreServices& services) {
  lolcode::generated::Lolcode::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace lolcode
