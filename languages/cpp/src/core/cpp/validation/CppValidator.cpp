#include "cpp/validation/CppValidator.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>

#include "cpp/CoreServices.hpp"
#include "cpp/CppGrammar.hpp"
#include "cursiv/grammar/Grammar.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/CstLeaf.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"

namespace cpp {

namespace {
template <class L>
inline constexpr std::string_view spelling{};
template <cursiv::str S, bool CI, class G>
inline constexpr std::string_view spelling<cursiv::detail::Lit<S, CI, G>> =
    S.view();
template <class E>
struct Words;
template <class... Es>
struct Words<cursiv::detail::Choice<Es...>> {
  static constexpr std::array<std::string_view, sizeof...(Es)> value{
      spelling<Es>...};
};
constexpr const auto& reserved =
    Words<std::remove_cvref_t<decltype(Cpp::ReservedWord)>>::value;
}  // namespace

void CppValidator::checkReservedNames(
    const ast::TranslationUnit& unit,
    cursiv::ValidationAcceptor& accept) const {
  const auto* document = unit.getDocument();
  if (!document) return;
  const auto& cst = document->parseResult.cst();
  const auto* grammar = cst.grammar();
  if (!grammar) return;
  cst.visitLeaves([&](const cursiv::CstLeaf& leaf) {
    // An attribute argument may contain any token, including keywords.
    // Its preserved token text is not an identifier use.
    const auto property = grammar->recordProperty(cst[leaf.id]);
    if (grammar->recordRule(cst[leaf.id]) != "ID" || property.empty() ||
        property == "text")
      return;
    const auto word = cst.text(leaf.id);
    if (std::ranges::find(reserved, word) != reserved.end())
      accept.error(cursiv::TextRange{leaf.begin, leaf.end},
                   "'" + std::string(word) + "' is a reserved word");
  });
}

void CppValidator::checkClass(const ast::ClassType& type,
                              cursiv::ValidationAcceptor& accept) const {
  if (type.keyword == "union" && !type.bases.empty())
    accept.error(type, "A union cannot have base classes.")
        .property<&ast::ClassType::bases>();
}

void CppValidator::checkPureSpecifier(
    const ast::MemberDeclarator& member,
    cursiv::ValidationAcceptor& accept) const {
  if (!member.init) return;
  if (!member.isPure) {
    // The operator closest to the name distinguishes f() from (*f)().
    const ast::Declarator* inner = nullptr;
    for (auto* d = member.declarator; d; d = d->nested)
      if (!d->pointers.empty() || !d->suffixes.empty()) inner = d;
    if (!inner || inner->suffixes.empty() ||
        !cursiv::ast_cast<ast::FunctionSuffix>(inner->suffixes.front()))
      return;
  }
  const auto* value = cursiv::ast_cast<ast::IntLit>(member.init);
  if (value && value->text == "0") {
    if (member.isPure) return;
    // Parenthesized expressions share the literal's AST node.
    const auto* doc = member.getDocument();
    if (doc && value->cstNodeId != cursiv::kNoNode &&
        doc->parseResult.cst().text(value->cstNodeId) == "0")
      return;
  }
  accept.error(member, "A pure-specifier must be exactly '= 0'.")
      .property<&ast::MemberDeclarator::init>();
}
namespace {
bool longRawDelimiter(std::string_view text) {
  const auto quote = text.find('"');
  if (quote == std::string_view::npos || quote == 0 || text[quote - 1] != 'R')
    return false;
  const auto open = text.find('(', quote + 1);
  return open != std::string_view::npos && open - quote - 1 > 16;
}
}  // namespace

void CppValidator::checkStringLiteral(
    const ast::StringLit& literal, cursiv::ValidationAcceptor& accept) const {
  for (std::size_t i = 0; i < literal.pieces.size(); ++i)
    if (longRawDelimiter(literal.pieces[i]))
      accept
          .error(literal,
                 "A raw-string delimiter may contain at most 16 characters.")
          .property<&ast::StringLit::pieces>(i);
}
void CppValidator::checkUserDefinedLiteral(
    const ast::UserDefinedLit& literal,
    cursiv::ValidationAcceptor& accept) const {
  if (longRawDelimiter(literal.text))
    accept
        .error(literal,
               "A raw-string delimiter may contain at most 16 characters.")
        .property<&ast::UserDefinedLit::text>();
}

void register_validation_checks(CppCoreServices& services) {
  services.validator = std::make_unique<const CppValidator>(services);
  services.validationRegistry->registerChecks<
      &CppValidator::checkReservedNames, &CppValidator::checkClass,
      &CppValidator::checkPureSpecifier, &CppValidator::checkStringLiteral,
      &CppValidator::checkUserDefinedLiteral>(*services.validator);
}

}  // namespace cpp
