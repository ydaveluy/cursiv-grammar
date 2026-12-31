#include "pddl/validation/PddlDocumentValidator.hpp"

#include <variant>

#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/utils/CaseFold.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pddl/ast.hpp"

namespace pddl {

std::optional<cursiv::Diagnostic> PddlDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (cursiv::ast_cast<ast::Type>(site.container) ||
      cursiv::foldedEqual(site.referenceText, "total-time"))
    return std::nullopt;
  const auto* const root =
      site.getDocument()->parseResult.valueAs<ast::Document>();
  if (const auto* const problem =
          root ? std::get_if<ast::Problem*>(&root->content) : nullptr;
      problem && !(*problem)->domainName)
    return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic) diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace pddl
