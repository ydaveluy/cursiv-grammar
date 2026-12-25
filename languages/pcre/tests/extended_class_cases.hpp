#pragma once

#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pcre/ast.hpp"

namespace pcre_audit {
namespace extended {
namespace a = pcre::ast;

inline std::string shape(const a::Node* node) {
  if (auto n = cursiv::ast_cast<a::ClassSetBinary>(node))
    return "(" + shape(n->left) + std::string(n->op) + shape(n->right) + ")";
  if (auto n = cursiv::ast_cast<a::ClassSetUnary>(node))
    return std::string(n->op) + shape(n->operand);
  if (auto n = cursiv::ast_cast<a::ClassSetGroup>(node))
    return "group(" + shape(n->expression) + ")";
  if (auto n = cursiv::ast_cast<a::ExtendedCharacterClass>(node))
    return shape(n->expression);
  if (auto n = cursiv::ast_cast<a::CharacterClass>(node)) {
    std::string text = n->negate ? "[^" : "[";
    for (auto atom : n->atoms) text += shape(atom);
    return text + "]";
  }
  if (auto n = cursiv::ast_cast<a::CharacterClassRange>(node))
    return shape(n->from) + "-" + shape(n->to);
  if (auto n = cursiv::ast_cast<a::Literal>(node)) return std::string(n->text);
  if (auto n = cursiv::ast_cast<a::CharacterType>(node))
    return std::string(n->text);
  if (auto n = cursiv::ast_cast<a::PosixCharacterClass>(node))
    return std::string(n->negate ? "[:^" : "[:") + std::string(n->name) + ":]";
  return "<missing>";
}

inline const a::Node* item(const cursiv::ParseResult& result,
                           std::size_t index = 0) {
  auto root = cursiv::ast_cast<a::Pcre>(result.value);
  const auto* sequence =
      root && root->pattern && root->pattern->branches.size() == 1
          ? root->pattern->branches[0]
          : nullptr;
  return sequence && index < sequence->items.size() ? sequence->items[index]
                                                    : nullptr;
}

inline bool owned(const cursiv::ParseResult& result) {
  std::unordered_set<const cursiv::AstNode*> nodes;
  bool ok = true;
  auto walk = [&](auto&& self, const cursiv::AstNode* node,
                  const cursiv::AstNode* parent) {
    if (!node || !nodes.insert(node).second) {
      ok = false;
      return;
    }
    if (node->parent != parent) ok = false;
    auto child = [&](const cursiv::AstNode* value) { self(self, value, node); };
    if (auto n = cursiv::ast_cast<a::Pcre>(node)) child(n->pattern);
    if (auto n = cursiv::ast_cast<a::Alternation>(node))
      for (auto value : n->branches) child(value);
    if (auto n = cursiv::ast_cast<a::Sequence>(node))
      for (auto value : n->items) child(value);
    if (auto n = cursiv::ast_cast<a::ExtendedCharacterClass>(node))
      child(n->expression);
    if (auto n = cursiv::ast_cast<a::ClassSetBinary>(node)) {
      child(n->left);
      child(n->right);
    }
    if (auto n = cursiv::ast_cast<a::ClassSetUnary>(node)) child(n->operand);
    if (auto n = cursiv::ast_cast<a::ClassSetGroup>(node)) child(n->expression);
    if (auto n = cursiv::ast_cast<a::CharacterClass>(node))
      for (auto value : n->atoms) child(value);
    if (auto n = cursiv::ast_cast<a::CharacterClassRange>(node)) {
      child(n->from);
      child(n->to);
    }
    if (auto n = cursiv::ast_cast<a::Quantified>(node)) {
      child(n->operand);
      for (auto value : n->annotations) child(value);
    }
  };
  walk(walk, result.value, nullptr);
  return ok && nodes.size() == result.nodes().size();
}
}  // namespace extended

template <class Language>
void extended_class_cases(const Language& language) {
  namespace a = pcre::ast;
  const auto& parser = *language.language.parser;

  auto parse = [&](std::string_view source) {
    auto result = cursiv::test::expectCleanParse(parser, source);

    CHECK(extended::owned(result));
    return result;
  };
  struct Case {
    std::string_view source, expected;
  };
  const Case valid[] = {
      {R"PC((?[[a]|[b]]))PC", "([a]|[b])"},
      {R"PC((?[[a]+[b]]))PC", "([a]+[b])"},
      {R"PC((?[[a-f]&[d-z]]))PC", "([a-f]&[d-z])"},
      {R"PC((?[[a-f]-[bd]]))PC", "([a-f]-[bd])"},
      {R"PC((?[[ab]^[bc]]))PC", "([ab]^[bc])"},
      {R"PC((?[[a-z]&![aeiou]]))PC", "([a-z]&![aeiou])"},
      {R"PC((?[!!\d]))PC", "!!\\d"},
      {R"PC((?[[a]|[b]&[c]]))PC", "([a]|([b]&[c]))"},
      {R"PC((?[[ab]-[b]+[b]]))PC", "(([ab]-[b])+[b])"},
      {R"PC((?[( [ab] - ([b] + [a]) ) | \x63]))PC",
       "(group(([ab]-group(([b]+[a]))))|\\x63)"},
      {R"PC((?[\d | [:alpha:]]))PC", "(\\d|[:alpha:])"},
      {R"PC((?[\pL & [^Q]]))PC", "(\\pL&[^Q])"},
      {R"PC((?[\n | \x41 | \b]))PC", "((\\n|\\x41)|\\b)"},
      {"(?[ [ a \t - c ] ])", "[a-c]"},
      {R"PC((?[[\Qa\E - z]]))PC", "[a-z]"},
      {R"PC((?[[\Qab\E - z]]))PC", "[ab-z]"},
      {R"PC((?[\Q\E\E [a] \Q\E + \E[b]]))PC", "([a]+[b])"},
      {R"PC((?[\  | \t]))PC", "(\\ |\\t)"},
      {R"PC((?[\g | \k]))PC", "(\\g|\\k)"},
      {"(?[[\\Q \t()&\\E]])", "[ \t()&]"},
      {R"PC((?[[:^digit:] & [a-z]]))PC", "([:^digit:]&[a-z])"},
      {"(?[[\n]])", "[\n]"},
      {R"PC((?[[\Q\E ^ a]]))PC", "[^a]"},
  };
  for (const auto& entry : valid) {
    auto result = parse(entry.source);
    const auto* set =
        cursiv::ast_cast<a::ExtendedCharacterClass>(extended::item(result));
    CHECK(set && extended::shape(set) == entry.expected);
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///extended-valid.pcre", "pcre", 0, std::string(entry.source)));
    document.language = &language.language;
    document.parseResult = std::move(result);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  {
    const auto result = parse(" (?[[a]]) +");
    const auto* first = cursiv::ast_cast<a::Literal>(extended::item(result, 0));
    const auto* set =
        cursiv::ast_cast<a::ExtendedCharacterClass>(extended::item(result, 1));
    const auto* repeat =
        cursiv::ast_cast<a::Quantified>(extended::item(result, 2));
    const auto* space =
        repeat ? cursiv::ast_cast<a::Literal>(repeat->operand) : nullptr;
    CHECK(first && first->text == " " && set && space && space->text == " " &&
          repeat->kind == a::QuantifierKind::plus);
  }
  {
    const auto result = parse(R"PC((?[[a]|[b]])+)PC");
    const auto* repeat =
        cursiv::ast_cast<a::Quantified>(extended::item(result));
    const auto* set =
        repeat ? cursiv::ast_cast<a::ExtendedCharacterClass>(repeat->operand)
               : nullptr;
    CHECK(repeat && repeat->kind == a::QuantifierKind::plus && set &&
          extended::shape(set) == "([a]|[b])");
  }
  for (std::string_view source :
       {R"PC((?[a]))PC", R"PC((?[[a][b]]))PC", R"PC((?[\Qx\E]))PC",
        "(?[\n\\d])", R"PC((?[[a]&]))PC", R"PC((?[]))PC", R"PC((?[()]))PC",
        R"PC((?[^[a]]))PC", R"PC((?[[a]] ))PC", R"PC((?[[a] #comment]))PC"}) {
    auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto& [source, code] :
       {std::pair{"(?[\\R])", "pcre.class-escape"},
        std::pair{"(?[\\C])", "pcre.class-escape"},
        std::pair{"(?[\\y])", "pcre.escape"},
        std::pair{"(?[[:bogus:]])", "pcre.posix-name"},
        std::pair{"(?[[z-a]])", "pcre.class-range"}}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///extended.pcre", "pcre", 0, std::string(source)));
    document.language = &language.language;
    document.parseResult =
        parser.parse(document.textDocument().getText(), cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered());
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    unsigned found = 0;
    for (const auto& d : diagnostics)
      if (d.code && d.code->isString() && d.code->string() == code) ++found;
    CHECK(found == 1);
  }
}
}  // namespace pcre_audit
