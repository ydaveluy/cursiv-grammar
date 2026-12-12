// Installs the services of the xpath language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "xpath/CoreServices.hpp"
#include "xpath/validation/XpathValidator.hpp"
#include "xpath/generated/Xpath/Module.hpp"

namespace xpath {

void install_core_module(XpathCoreServices& services) {
  xpath::generated::Xpath::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace xpath
