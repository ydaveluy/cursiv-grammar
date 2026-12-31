// Installs the services of the doiurl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "doiurl/CoreServices.hpp"
#include "doiurl/generated/Doiurl/Module.hpp"
#include "doiurl/validation/DoiurlValidator.hpp"

namespace doiurl {

void install_core_module(DoiurlCoreServices& services) {
  doiurl::generated::Doiurl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace doiurl
