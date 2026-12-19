// Installs the services of the tinybasic language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "tinybasic/CoreServices.hpp"
#include "tinybasic/generated/Tinybasic/Module.hpp"
#include "tinybasic/validation/TinybasicValidator.hpp"

namespace tinybasic {

void install_core_module(TinybasicCoreServices& services) {
  tinybasic::generated::Tinybasic::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace tinybasic
