#include "graphstreamdgs/validation/GraphstreamDgsDocumentValidator.hpp"

#include "graphstreamdgs/ast.hpp"

namespace graphstreamdgs {

std::optional<cursiv::Diagnostic>
GraphstreamDgsDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (cursiv::ast_cast<ast::ChangeNode>(site.container) ||
      cursiv::ast_cast<ast::ChangeEdge>(site.container))
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace graphstreamdgs
