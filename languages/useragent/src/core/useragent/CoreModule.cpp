// Installs the services of the useragent language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "useragent/CoreServices.hpp"
#include "useragent/validation/UseragentValidator.hpp"
#include "useragent/generated/Useragent/Module.hpp"

namespace useragent {

void install_core_module(UseragentCoreServices& services) {
  useragent::generated::Useragent::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace useragent
