// Installs the services of the url language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "url/CoreServices.hpp"
#include "url/generated/Url/Module.hpp"
#include "url/validation/UrlValidator.hpp"

namespace url {

void install_core_module(UrlCoreServices& services) {
  url::generated::Url::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace url
