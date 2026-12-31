#include "basic/validation/BasicDocumentValidator.hpp"

#include <algorithm>

#include "basic/ast.hpp"
#include "cursiv/workspace/Document.hpp"

namespace basic {

std::vector<cursiv::Diagnostic> BasicDocumentValidator::validateDocument(
    const cursiv::Document& document, const cursiv::CancellationToken& token,
    const cursiv::ValidationOptions& options) const {
  auto diagnostics =
      DefaultDocumentValidator::validateDocument(document, token, options);
  const auto includes = [](const cursiv::AstNode* node) {
    const auto* const statement = cursiv::ast_cast<ast::ArgStmt>(node);
    return statement && statement->kind == ast::ArgKind::include_;
  };
  if (std::ranges::any_of(document.parseResult.nodes(), includes))
    std::erase_if(diagnostics, [](const cursiv::Diagnostic& diagnostic) {
      return cursiv::dataCode(diagnostic) == cursiv::kLinkingError;
    });
  return diagnostics;
}

std::optional<cursiv::Diagnostic> BasicDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic && !cursiv::ast_cast<ast::GotoStmt>(site.container) &&
      !cursiv::ast_cast<ast::GosubStmt>(site.container))
    diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace basic
