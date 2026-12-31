#include "pegen/validation/PegenDocumentValidator.hpp"

#include <algorithm>
#include <string>
#include <string_view>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "pegen/ast.hpp"
#include "pegen/references/PegenScopeProvider.hpp"

namespace pegen {
namespace {

// The token names of CPython, with ASYNC and AWAIT of its older versions.
constexpr std::string_view kTokens[] = {
    "AMPER",
    "AMPEREQUAL",
    "ASYNC",
    "AT",
    "ATEQUAL",
    "AWAIT",
    "CIRCUMFLEX",
    "CIRCUMFLEXEQUAL",
    "COALESCE",
    "COLON",
    "COLONEQUAL",
    "COMMA",
    "COMMENT",
    "DEDENT",
    "DOT",
    "DOUBLESLASH",
    "DOUBLESLASHEQUAL",
    "DOUBLESTAR",
    "DOUBLESTAREQUAL",
    "ELLIPSIS",
    "ENCODING",
    "ENDMARKER",
    "EQEQUAL",
    "EQUAL",
    "ERRORTOKEN",
    "EXCLAMATION",
    "FSTRING_END",
    "FSTRING_MIDDLE",
    "FSTRING_START",
    "GREATER",
    "GREATEREQUAL",
    "INDENT",
    "LBRACE",
    "LEFTSHIFT",
    "LEFTSHIFTEQUAL",
    "LESS",
    "LESSEQUAL",
    "LPAR",
    "LSQB",
    "MINEQUAL",
    "MINUS",
    "NAME",
    "NEWLINE",
    "NL",
    "NOTEQUAL",
    "NUMBER",
    "OP",
    "PERCENT",
    "PERCENTEQUAL",
    "PLUS",
    "PLUSEQUAL",
    "RARROW",
    "RBRACE",
    "RIGHTSHIFT",
    "RIGHTSHIFTEQUAL",
    "RPAR",
    "RSQB",
    "SEMI",
    "SLASH",
    "SLASHEQUAL",
    "SOFT_KEYWORD",
    "STAR",
    "STAREQUAL",
    "STRING",
    "TILDE",
    "TSTRING_END",
    "TSTRING_MIDDLE",
    "TSTRING_START",
    "TYPE_COMMENT",
    "TYPE_IGNORE",
    "VBAR",
    "VBAREQUAL",
};
static_assert(std::ranges::is_sorted(kTokens));

}  // namespace

bool PegenDocumentValidator::mayMissRules(
    const cursiv::Document& document) const {
  const auto* const grammar = document.parseResult.valueAs<ast::Grammar>();
  // pegen refuses such a file alone, so it is a part of another.
  if (grammar != nullptr &&
      std::ranges::none_of(
          grammar->metas,
          [](const ast::Meta* meta) { return meta->name == "trailer"; }) &&
      document.localSymbols.visitNamed(grammar, {"start", true},
                                       [](const auto&) { return false; }))
    return true;
  // A file that is not at hand, or one that includes others.
  return std::ranges::any_of(
      includedFiles(document), [this](const std::string& uri) {
        const auto included = shared.documents->getDocument(uri);
        return !included || !includedFiles(*included).empty();
      });
}

std::optional<cursiv::Diagnostic> PegenDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (std::ranges::binary_search(kTokens, site.referenceText) ||
      mayMissRules(*site.document))
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace pegen
