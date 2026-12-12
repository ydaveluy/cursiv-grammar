// Installs the services of the sparql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cursiv/parser/Parser.hpp"
#include "sparql/CodepointEscapes.hpp"
#include "sparql/CoreServices.hpp"
#include "sparql/validation/SparqlValidator.hpp"
#include "sparql/generated/Sparql/Module.hpp"

namespace sparql {

void install_core_module(SparqlCoreServices& services) {
  sparql::generated::Sparql::installGeneratedModule(services);
  services.parser = cursiv::translatingParser(std::move(services.parser),
                                               translate_codepoint_escapes);
  register_validation_checks(services);
}

}  // namespace sparql
