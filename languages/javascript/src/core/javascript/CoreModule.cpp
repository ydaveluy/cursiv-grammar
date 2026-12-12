// Installs the services of the javascript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "javascript/CoreServices.hpp"
#include "javascript/validation/JavaScriptValidator.hpp"
#include "javascript/generated/JavaScript/Module.hpp"

namespace javascript {

void install_core_module(JavaScriptCoreServices& services) {
  javascript::generated::JavaScript::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace javascript
