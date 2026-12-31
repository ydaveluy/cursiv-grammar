// Installs the services of the codeql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "codeql/CoreServices.hpp"
#include "codeql/generated/Codeql/Module.hpp"
#include "codeql/validation/CodeqlValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace codeql {

void install_core_module(CodeqlCoreServices& services) {
  codeql::generated::Codeql::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace codeql
