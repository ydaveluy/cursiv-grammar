// Installs the services of the xquery language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "xquery/CoreServices.hpp"
#include "xquery/generated/XQuery/Module.hpp"
#include "xquery/validation/XQueryValidator.hpp"

namespace xquery {

void install_core_module(XQueryCoreServices& services) {
  xquery::generated::XQuery::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace xquery
