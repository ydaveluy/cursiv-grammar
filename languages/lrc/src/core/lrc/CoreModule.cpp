// Installs the services of the lrc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "lrc/CoreServices.hpp"
#include "lrc/generated/Lrc/Module.hpp"
#include "lrc/validation/LrcValidator.hpp"

namespace lrc {

void install_core_module(LrcCoreServices& services) {
  lrc::generated::Lrc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace lrc
