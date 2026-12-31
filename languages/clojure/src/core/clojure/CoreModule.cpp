// Installs the services of the clojure language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "clojure/CoreServices.hpp"
#include "clojure/generated/Clojure/Module.hpp"
#include "clojure/validation/ClojureValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace clojure {

void install_core_module(ClojureCoreServices& services) {
  clojure::generated::Clojure::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace clojure
