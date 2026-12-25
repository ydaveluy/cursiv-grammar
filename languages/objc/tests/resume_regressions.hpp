#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"

// These cases distinguish token spelling from decoded character/code-unit
// limits.
namespace objc_resume {
inline void run(const objc::ObjcCoreServices& services) {
  const auto tree = [&](const cursiv::ParseResult& result,
                        std::string_view source) {
    CHECK(result.value);
    CHECK(result.cst().text() == source);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      const bool unseen = seen.insert(&node).second;
      CHECK(unseen);
      if (!unseen) return;
      CHECK(node.cstNodeId != cursiv::kNoNode);
      CHECK(node.cstNodeId < result.cst().size());
      if (node.cstNodeId != cursiv::kNoNode &&
          node.cstNodeId < result.cst().size()) {
        const auto& span = result.cst()[node.cstNodeId];
        CHECK(span.begin <= span.end);
        CHECK(span.end <= source.size());
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            self(self, child);
          });
    };
    if (result.value) walk(walk, *result.value);
    CHECK(seen.size() == result.nodes().size());
  };
  const auto hasCode = [](const auto& validation, std::string_view code) {
    for (const auto& diagnostic : validation.diagnostics)
      if (diagnostic.code && *diagnostic.code == code) return true;
    return false;
  };
  struct Literal {
    std::string_view text;
    bool nativeValid;
  };
  const Literal numbers[] = {
      {"1lL", false},     {"1Ll", false},    {"1ulL", false},
      {"1uLl", false},    {"1lLu", false},   {"1Llu", false},
      {"1wB", false},     {"1Wb", false},    {"1uWb", false},
      {"1UwB", false},    {"1wbU", true},    {"1WBU", true},
      {"1uWB", true},     {"1Uwb", true},    {"1wb", true},
      {"1WB", true},      {"1U", true},      {"1UL", true},
      {"1Lu", true},      {"1LLU", true},    {"1.f32", false},
      {"1.f64", false},   {"1.f128", false}, {"1.q", true},
      {"1.Q", true},      {"1.f16", true},   {"1.F16", true},
      {"1.f128x", false}, {"1.i", true},     {"1.fi", true},
      {"1.0if", true},    {"1.j", true},     {"1.0f16i", true},
      {"1lLi", false},    {"1iLL", true},    {"1i", true},
      {"1ui", true},      {"1wbj", true},    {"1LiL", false},
      {"1uil", true},     {"1Lui", true},    {"1iU", true},
  };
  for (const auto& literal : numbers) {
    const std::string source =
        "_Complex double value=" + std::string(literal.text) + ";";
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto nodes = objc_native::nodes<objc::ast::NumberLit>(result);
    tree(result, source);
    CHECK(nodes.size() == 1);
    if (nodes.size() == 1) CHECK(nodes[0]->text == literal.text);
    const auto validation = cursiv::test::validationHelper(services, source);
    CHECK(hasCode(validation, "objc.number") == !literal.nativeValid);
  }
  const Literal characters[] = {
      {"'ab'", true},         {"L'ab'", false},       {"u'ab'", false},
      {"U'ab'", false},       {"u8'ab'", false},      {"'é'", false},
      {"L'é'", true},         {"u'é'", true},         {"U'é'", true},
      {"u8'é'", false},       {"u'😀'", false},       {"U'😀'", true},
      {"L'😀'", true},        {"'\\777'", false},     {"L'\\777'", true},
      {"u'\\777'", true},     {"u8'\\777'", false},   {"'\\x100'", false},
      {"L'\\x100'", true},    {"u'\\x10000'", false}, {"U'\\x110000'", true},
      {"'\\400'", false},     {"'\\377'", true},      {"u'\\U0001F600'", false},
      {"u8'\\u00E9'", false},
  };
  for (const auto& literal : characters) {
    const std::string source =
        "unsigned long value=" + std::string(literal.text) + ";";
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto nodes = objc_native::nodes<objc::ast::CharLit>(result);
    tree(result, source);
    CHECK(nodes.size() == 1);
    if (nodes.size() == 1) CHECK(nodes[0]->text == literal.text);
    const auto validation = cursiv::test::validationHelper(services, source);
    CHECK(hasCode(validation, "objc.character") == !literal.nativeValid);
  }
  const std::string_view strings[] = {
      "@/*gap*/\"a\"",       "@//gap\n\"a\"",
      "@\\\n\"a\"",          "@/* \"comment\nignored\" */\"a\"",
      "@/* \"\\x\" */\"a\"", "@// gap \\\ncontinued\n\"a\"",
  };
  for (const auto literal : strings) {
    const std::string source =
        "id f(void){return " + std::string(literal) + ";}";
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto nodes = objc_native::nodes<objc::ast::StringLit>(result);
    tree(result, source);
    CHECK(nodes.size() == 1);
    if (nodes.size() == 1) {
      CHECK(nodes[0]->pieces.size() == 1);
      if (nodes[0]->pieces.size() == 1) CHECK(nodes[0]->pieces[0] == literal);
      CHECK(result.cst().text(nodes[0]->cstNodeId) == literal);
    }
    CHECK(cursiv::test::validationHelper(services, source).diagnostics.empty());
  }
  const std::string byte(1, static_cast<char>(0xFF));
  const std::string byteControls[] = {
      "const char*s=\"" + byte + "\";",
      "int value='" + byte + "';",
      "id f(void){return @\"" + byte + "\";}",
      "const char*s=u8\"" + byte + "\";",
      "int value=u8'" + byte + "';",
      "const int*s=L\"" + byte + "\";",
  };
  for (std::size_t i = 0; i < std::size(byteControls); ++i) {
    const auto& source = byteControls[i];
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    tree(result, source);
    const auto validation = cursiv::test::validationHelper(services, source);
    CHECK(validation.diagnostics.empty() == (i < 3));
  }
}
}  // namespace objc_resume
