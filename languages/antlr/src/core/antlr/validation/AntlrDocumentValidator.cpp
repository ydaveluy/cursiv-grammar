#include "antlr/validation/AntlrDocumentValidator.hpp"

#include <algorithm>

#include "antlr/ast.hpp"
#include "antlr/references/AntlrScopeProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "cursiv/workspace/IndexManager.hpp"

namespace antlr {
namespace {

// Whether a grammar of the workspace imports the one of `document`.
bool isImported(const cursiv::Document& document,
                const cursiv::SharedCoreServices& shared) {
  const auto& grammar = *document.parseResult.value;
  return !shared.indexManager->visitReferences(
      {document.id, cursiv::cstNodeIdOf(grammar)}, cursiv::kNoCancel,
      [&](const cursiv::ReferenceDescription& use) {
        const auto source = shared.documents->getDocument(use.sourceDocumentId);
        return !source ||
               std::ranges::none_of(
                   source->parseResult.valueAs<ast::Grammar>()->imports,
                   [&](const auto* imported) {
                     return imported->grammar.target() == &grammar;
                   });
      });
}

}  // namespace

std::optional<cursiv::Diagnostic> AntlrDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& reference, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  // The name may come from a grammar outside the workspace, or from one that
  // imports this one.
  if (reference.filter().accepts(&cursiv::kAstTypeTag<ast::Grammar>) ||
      !static_cast<const AntlrScopeProvider&>(*services.scopeProvider)
           .reach(reference)
           .complete ||
      isImported(*reference.getDocument(), shared))
    return std::nullopt;

  const bool parser =
      !cursiv::containerOfType<ast::LexerRule>(reference.container);
  // `checkElement` reports a parser rule named in a lexer rule.
  if (!parser && cursiv::ast_cast<ast::RuleRef>(reference.container))
    return std::nullopt;

  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(reference, why, range);
  // ANTLR defines the unknown token of a parser rule.
  if (parser && cursiv::ast_cast<ast::TokenRef>(reference.container))
    diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace antlr
