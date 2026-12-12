// Installs the services of the clojure language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "clojure/CoreServices.hpp"
#include "clojure/validation/ClojureValidator.hpp"
#include "clojure/generated/Clojure/Module.hpp"

namespace clojure {

void install_core_module(ClojureCoreServices& services) {
  clojure::generated::Clojure::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace clojure
