// Installs the services of the sparql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "sparql/CodepointEscapeTranslator.hpp"
#include "sparql/CoreServices.hpp"
#include "sparql/generated/Sparql/Module.hpp"
#include "sparql/references/SparqlScopeComputation.hpp"
#include "sparql/validation/SparqlValidator.hpp"

namespace sparql {

void install_core_module(SparqlCoreServices& services) {
  sparql::generated::Sparql::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<CodepointEscapeTranslator>();
  services.scopeComputation =
      std::make_unique<SparqlScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sparql
