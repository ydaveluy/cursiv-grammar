// Installs the services of the url language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "url/CoreServices.hpp"
#include "url/validation/UrlValidator.hpp"
#include "url/generated/Url/Module.hpp"

namespace url {

void install_core_module(UrlCoreServices& services) {
  url::generated::Url::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace url
