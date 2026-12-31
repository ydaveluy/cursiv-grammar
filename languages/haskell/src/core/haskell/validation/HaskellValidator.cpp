#include "haskell/validation/HaskellValidator.hpp"

#include <memory>

#include "cursiv/syntax-tree/CstUtils.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "haskell/CoreServices.hpp"

namespace haskell {
namespace {

std::size_t lineStart(std::string_view text, std::size_t offset) {
  if (offset == 0) return 0;
  const auto newline = text.find_last_of("\r\n\f", offset - 1);
  return newline == std::string_view::npos ? 0 : newline + 1;
}

std::size_t column(std::string_view prefix) {
  std::size_t result = 0;
  for (const unsigned char ch : prefix) {
    if (ch == '\t')
      result += 8 - result % 8;
    else if ((ch & 0xc0) != 0x80)
      ++result;
  }
  return result;
}

void checkInlineLayout(const cursiv::AstNode& block, const auto& statements,
                       cursiv::ValidationAcceptor& accept) {
  if (statements.size() < 2) return;
  const auto text = accept.document().textDocument().getText();
  const auto first = accept.spanOf(*statements.front());
  const auto firstLine = lineStart(text, first.begin);
  if (firstLine != lineStart(text, accept.spanOf(block).begin)) return;
  if (const auto brace = accept.keywordSpan(block, "{", 0);
      brace && brace->begin < first.begin)
    return;

  const auto indent = column(text.substr(firstLine, first.begin - firstLine));
  auto previous = first;
  const auto& cst = accept.document().parseResult.cst();
  for (std::size_t i = 1; i < statements.size(); ++i) {
    const auto at = accept.spanOf(*statements[i]);
    const auto between = text.substr(previous.begin, at.begin - previous.begin);
    if (const auto newline = between.find_last_of("\r\n\f");
        newline != std::string_view::npos) {
      const auto line = previous.begin + newline + 1;
      if (column(text.substr(line, at.begin - line)) != indent) {
        const auto separator = cursiv::findLeafBeforeOffset(cst, at.begin);
        if (!separator || separator.begin < previous.end ||
            text.substr(separator.begin, separator.end - separator.begin) !=
                ";")
          accept.error(
              *statements[i],
              "Align this statement with the first statement of the do block.",
              "haskell.do-layout");
      }
    }
    previous = at;
  }
}

}  // namespace

void HaskellValidator::checkDo(const ast::DoExpr& node,
                               cursiv::ValidationAcceptor& accept) const {
  checkInlineLayout(node, node.stmts, accept);
  if (node.stmts.empty() || !node.stmts.back()->value ||
      node.stmts.back()->bindPattern)
    accept.error(node, "A do block must end with an expression.",
                 "haskell.do-result");
}

void HaskellValidator::checkFixity(const ast::FixityDecl& node,
                                   cursiv::ValidationAcceptor& accept) const {
  if (!node.precedence) return;
  const auto digits = *node.precedence;
  if (digits.find_first_not_of("0_") < digits.size() - 1)
    accept.error(node, "Precedence must be between 0 and 9.",
                 "haskell.fixity-precedence")
        .property<&ast::FixityDecl::precedence>();
}

void HaskellValidator::checkRec(const ast::DoStmt& node,
                                cursiv::ValidationAcceptor& accept) const {
  checkInlineLayout(node, node.recStmts, accept);
}

void register_validation_checks(HaskellCoreServices& services) {
  using V = HaskellValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkDo, &V::checkRec, &V::checkFixity>(
          *services.validator);
}

}  // namespace haskell
