#include "bison/validation/BisonDocumentValidator.hpp"

#include "bison/ast.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "cursiv/workspace/NameQuery.hpp"

namespace bison {

std::optional<cursiv::Diagnostic> BisonDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  const auto name = site.referenceText;
  if (name.starts_with('\'') || name.starts_with('"')) return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  // In a rule body, a name that some `%prec` uses is a token.
  const auto* const user = site.container->parent;
  const bool error =
      cursiv::ast_cast<ast::Directive>(user) ||
      (cursiv::ast_cast<ast::Alternative>(user) &&
       site.document->localSymbols.visitNamed(
           site.document->parseResult.value, {name, true},
           [](const cursiv::AstNodeDescription&) { return false; }));
  if (diagnostic && !error)
    diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace bison
