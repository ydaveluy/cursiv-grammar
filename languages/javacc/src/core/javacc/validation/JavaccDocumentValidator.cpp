#include "javacc/validation/JavaccDocumentValidator.hpp"

#include <algorithm>
#include <variant>

#include "cursiv/utils/CaseFold.hpp"
#include "cursiv/workspace/Document.hpp"
#include "javacc/ast.hpp"

namespace javacc {
namespace {

// Option names ignore case.
bool userTokenManager(const cursiv::Document& document) {
  const auto* const input = document.parseResult.valueAs<ast::JavaccInput>();
  return input && std::ranges::any_of(input->options, [](const auto* option) {
           const auto* const value = std::get_if<bool>(&option->value);
           return value && *value &&
                  cursiv::foldedEqual(option->name, "USER_TOKEN_MANAGER");
         });
}

}  // namespace

std::optional<cursiv::Diagnostic> JavaccDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (cursiv::ast_cast<ast::ExpansionCallUnit>(site.container))
    return diagnostic;
  if (userTokenManager(*site.document)) return std::nullopt;
  // JavaCC ignores such an entry.
  if (diagnostic && cursiv::ast_cast<ast::RegexprSpec>(site.container->parent))
    diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace javacc
