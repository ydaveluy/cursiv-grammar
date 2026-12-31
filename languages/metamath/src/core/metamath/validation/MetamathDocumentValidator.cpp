#include "metamath/validation/MetamathDocumentValidator.hpp"

#include <algorithm>

#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/IndexManager.hpp"
#include "metamath/ast.hpp"
#include "metamath/validation/MetamathValidator.hpp"

namespace metamath {

std::optional<cursiv::Diagnostic> MetamathDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  // The label check reports a malformed one.
  if (cursiv::ast_cast<ast::LabelRef>(site.container) &&
      !validLabel(site.referenceText))
    return std::nullopt;
  const auto& document = *site.getDocument();
  // A file that another one includes shares its names.
  const auto file = cursiv::uriFileName(document.uri);
  if (!shared.indexManager->visitByName(
          {file, true}, [](const cursiv::AstNodeDescription& entry) {
            return !entry.type->derivesFrom(
                &cursiv::kAstTypeTag<ast::IncludeStmt>);
          }))
    return std::nullopt;
  bool includes = false;
  _includes.withValue(
      document.id,
      [&] {
        return std::ranges::any_of(
            document.parseResult.nodes(), [](const cursiv::AstNode* node) {
              return cursiv::ast_cast<ast::IncludeStmt>(node) != nullptr;
            });
      },
      [&](const bool& found) { includes = found; });
  if (includes) return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace metamath
