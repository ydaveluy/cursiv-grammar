// Installs the services of the webidl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "webidl/CoreServices.hpp"
#include "webidl/generated/Webidl/Module.hpp"
#include "webidl/validation/WebidlValidator.hpp"

namespace webidl {

void install_core_module(WebidlCoreServices& services) {
  webidl::generated::Webidl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace webidl
