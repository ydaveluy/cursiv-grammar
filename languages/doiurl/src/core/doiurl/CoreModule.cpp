// Installs the services of the doiurl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "doiurl/CoreServices.hpp"
#include "doiurl/validation/DoiurlValidator.hpp"
#include "doiurl/generated/Doiurl/Module.hpp"

namespace doiurl {

void install_core_module(DoiurlCoreServices& services) {
  doiurl::generated::Doiurl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace doiurl
