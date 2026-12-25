#pragma once
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "less/CoreServices.hpp"
#include "less/LessGrammar.hpp"

namespace less_selector_order_cases {
struct Case {
  const char* name;
  std::string_view source;
  std::vector<std::string_view> labels;
  std::vector<std::string_view> combinators;
  bool guard;
};
inline const Case cases[] = {
    {"attribute-pseudo-attribute",
     "a[x]:hover[y]{}",
     {"a", "[x]", ":hover", "[y]"},
     {"", "", "", ""},
     false},
    {"pseudo-two-attributes",
     "a:hover[x][y]{}",
     {"a", ":hover", "[x]", "[y]"},
     {"", "", "", ""},
     false},
    {"attribute-name-attribute",
     "[x]a[y]{}",
     {"[x]", "a", "[y]"},
     {"", "", ""},
     false},
    {"two-attributes", "[x][y]{}", {"[x]", "[y]"}, {"", ""}, false},
    {"child-attribute", "a > [x]{}", {"a", "[x]"}, {"", ">"}, false},
    {"sibling-attribute", "a + [x]{}", {"a", "[x]"}, {"", "+"}, false},
    {"general-sibling-attribute", "a ~ [x]{}", {"a", "[x]"}, {"", "~"}, false},
    {"attribute-child-name", "[x] > a{}", {"[x]", "a"}, {"", ">"}, false},
    {"space-attribute", "a [x]{}", {"a", "[x]"}, {"", " "}, false},
    {"comment-attribute", "a/**/[x]{}", {"a", "[x]"}, {"", ""}, false},
    {"spaced-comment-attribute",
     "a /*x*/ [x]:focus{}",
     {"a", "[x]", ":focus"},
     {"", " ", ""},
     false},
    {"guarded-order",
     "a[x]:hover when (1=1) {}",
     {"a", "[x]", ":hover"},
     {"", "", ""},
     true},
    {"child-id", "a > #x{}", {"a", "#x"}, {"", ">"}, false},
    {"child-pseudo", "a > :hover{}", {"a", ":hover"}, {"", ">"}, false},
    {"child-wildcard", "a > *{}", {"a", "*"}, {"", ">"}, false},
    {"child-parent", "a > &{}", {"a", "&"}, {"", ">"}, false},
    {"space-pseudo", "a :hover{}", {"a", ":hover"}, {"", " "}, false},
    {"comment-before-child", "a/**/>[x]{}", {"a", "[x]"}, {"", ">"}, false},
};
inline std::string name(const less::ast::Name* value) {
  std::string text;
  if (value)
    for (const auto& part : value->parts)
      if (const auto* raw = std::get_if<std::string_view>(&part)) text += *raw;
  return text;
}
inline std::string label(const less::ast::Element* element) {
  namespace a = less::ast;
  if (const auto* v = cursiv::ast_cast<a::Attrib>(element))
    return "[" + std::string(v->name) + "]";
  if (const auto* v = cursiv::ast_cast<a::NamedElement>(element))
    return name(v->name);
  if (const auto* v = cursiv::ast_cast<a::IdElement>(element))
    return "#" + name(v->name);
  if (const auto* v = cursiv::ast_cast<a::Pseudo>(element))
    return (v->isClass ? "::" : ":") + std::string(v->name);
  if (cursiv::ast_cast<a::ParentRefElement>(element)) return "&";
  if (cursiv::ast_cast<a::WildcardElement>(element)) return "*";
  return "<unexpected component>";
}
inline std::string_view combinator(const less::ast::Element& element) {
  if (element.prefix) switch (*element.prefix) {
      case less::ast::SelectorPrefix::child:
        return ">";
      case less::ast::SelectorPrefix::sibling:
        return "+";
      case less::ast::SelectorPrefix::general_sibling:
        return "~";
    }
  return element.descendant ? " " : "";
}
inline void run(const less::LessCoreServices& services) {
  namespace a = less::ast;

  for (const auto& test : cases) {
    const auto parsed = services.parser->parse(test.source, cursiv::kNoCancel);
    const auto* sheet = parsed.valueAs<a::Stylesheet>();
    const auto* rule = sheet && sheet->statements.size() == 1
                           ? cursiv::ast_cast<a::Ruleset>(sheet->statements[0])
                           : nullptr;
    const auto* selector =
        rule && rule->selectors && rule->selectors->items.size() == 1
            ? rule->selectors->items[0]
            : nullptr;
    const bool clean = parsed.accepted && !parsed.cst().recovered() &&
                       parsed.diagnostics.empty() && sheet;
    CHECK(clean && selector && selector->elements.size() == test.labels.size());
    if (!clean || !selector) continue;
    CHECK(parsed.cst().text() == test.source);
    CHECK((selector->guard != nullptr) == test.guard);
    if (selector->elements.size() == test.labels.size()) {
      for (std::size_t i = 0; i < test.labels.size(); ++i) {
        const auto* element = selector->elements[i];
        CHECK(label(element) == test.labels[i]);
        CHECK(element && combinator(*element) == test.combinators[i] &&
              !(element->prefix && element->descendant));
        CHECK(element && element->parent == selector);
      }
    }
    std::unordered_set<const cursiv::AstNode*> seen;
    std::vector<const cursiv::AstNode*> work = {parsed.value};
    while (!work.empty()) {
      const auto* node = work.back();
      work.pop_back();
      if (!seen.insert(node).second) {
        CHECK(!"unique ownership");
        continue;
      }
      services.astReflection->visitProperties(*node, [&](auto, auto,
                                                         const auto& child) {
        CHECK(child.parent == node && node->cstNodeId < parsed.cst().size() &&
              child.cstNodeId < parsed.cst().size() &&
              parsed.cst().contains(node->cstNodeId, child.cstNodeId));
        work.push_back(&child);
      });
    }
    CHECK(seen.size() == parsed.nodes().size() && !parsed.value->parent);
  }
  for (std::string_view bad : {"", "a", "'", "'a", "a'", "'a\""}) {
    const auto converted = less::unquote(bad);
    CHECK(!converted && !converted.error.empty());
  }
  for (const auto& pair :
       {std::pair<std::string_view, std::string_view>{"\"\"", ""},
        {"\"a\r\nb\"", "a\nb"},
        {R"less('a\'b')less", R"less(a\'b)less"}}) {
    const auto converted = less::unquote(pair.first);
    CHECK(converted && *converted.value == pair.second);
  }
  const std::string lineSource = "@x: \"a\r\nb\";";
  CHECK(lineSource.find('\r') != std::string::npos);
  const auto lineResult =
      cursiv::test::expectCleanParse(*services.parser, lineSource);
  const a::StringLit* value = nullptr;
  for (const auto* node : lineResult.nodes())
    if (const auto* v = cursiv::ast_cast<a::StringLit>(node)) value = v;
  CHECK(value && value->value == "a\nb");
}
}  // namespace less_selector_order_cases
