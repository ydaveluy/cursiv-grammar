// Installs the services of the yini language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "yini/CoreServices.hpp"
#include "yini/generated/Yini/Module.hpp"
#include "yini/validation/YiniValidator.hpp"

namespace yini {

void install_core_module(YiniCoreServices& services) {
  yini::generated::Yini::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace yini
