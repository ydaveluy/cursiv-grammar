#include "pf/validation/PfDocumentValidator.hpp"

#include <algorithm>

#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/IndexManager.hpp"
#include "pf/ast.hpp"

namespace pf {

std::optional<cursiv::Diagnostic> PfDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  // pf ends the name of a macro at a `.` or a `-`.
  if (!cursiv::ast_cast<ast::MacroRef>(site.container) ||
      site.referenceText.find_first_of(".-") != std::string_view::npos)
    return std::nullopt;
  const auto& document = *site.getDocument();
  // A file that another one includes shares its macros.
  const auto file = cursiv::uriFileName(document.uri);
  if (!shared.indexManager->visitByName(
          {file, true}, [](const cursiv::AstNodeDescription& entry) {
            return !entry.type->derivesFrom(&cursiv::kAstTypeTag<ast::Include>);
          }))
    return std::nullopt;
  bool includes = false;
  _includes.withValue(
      document.id,
      [&] {
        return std::ranges::any_of(
            document.parseResult.nodes(), [](const cursiv::AstNode* node) {
              return cursiv::ast_cast<ast::Include>(node) != nullptr;
            });
      },
      [&](const bool& found) { includes = found; });
  if (includes) return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace pf
