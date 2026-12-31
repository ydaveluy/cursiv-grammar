// Installs the services of the http language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "http/CoreServices.hpp"
#include "http/generated/Http/Module.hpp"
#include "http/validation/HttpValidator.hpp"

namespace http {

void install_core_module(HttpCoreServices& services) {
  http::generated::Http::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace http
