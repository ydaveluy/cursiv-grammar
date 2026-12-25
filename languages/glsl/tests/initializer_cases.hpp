#pragma once

#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "glsl/ast.hpp"

namespace glsl_initializers {
inline void run(const auto& language) {
  namespace a = glsl::ast;

  constexpr std::string_view source = R"GLSL(#version 460
float a[2][2] = {{1.0,2.0,},{3.0,4.0,},};
void main() {}
)GLSL";
  auto owned = [&](const cursiv::ParseResult& parsed) {
    if (!parsed.value) return false;
    bool valid = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        valid = false;
        return;
      }
      language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            valid &= child.parent == &node &&
                     parsed.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *parsed.value);
    return valid && seen.size() == parsed.nodes().size();
  };
  const auto result = cursiv::test::expectCleanParse(*language.parser, source);
  CHECK(owned(result));
  unsigned lists = 0, numbers = 0;
  bool nested = false;
  for (const auto* node : result.nodes()) {
    if (const auto* list = cursiv::ast_cast<a::ListInit>(node)) {
      ++lists;
      CHECK(list->items.size() == 2);
      nested |= list->items.size() == 2 &&
                cursiv::ast_cast<a::ListInit>(list->items[0]) &&
                cursiv::ast_cast<a::ListInit>(list->items[1]);
    }
    if (const auto* number = cursiv::ast_cast<a::NumberLit>(node)) {
      if (number->text == "1.0" || number->text == "2.0" ||
          number->text == "3.0" || number->text == "4.0")
        ++numbers;
    }
  }
  CHECK(lists == 3);
  CHECK(nested);
  CHECK(numbers == 4);
  constexpr std::string_view extension = R"GLSL(#version 460
#extension GL_EXT_null_initializer : require
struct S { float x; }; S s = {}; void main() {}
)GLSL";
  const auto empty =
      cursiv::test::expectCleanParse(*language.parser, extension);
  bool emptyList = false;
  for (const auto* node : empty.nodes())
    if (const auto* list = cursiv::ast_cast<a::ListInit>(node))
      emptyList |= list->items.empty();
  CHECK(emptyList);
  CHECK(owned(empty));
  for (const auto source :
       {"#version 460\nfloat a[1] = {,}; void main() {}\n",
        "#version 460\nfloat a[1][1] = {{,}}; void main() {}\n",
        "#version 460\nfloat a[2] = {1.0,,2.0}; void main() {}\n",
        "#version 460\n#extension GL_EXT_null_initializer : require\nstruct S "
        "{ float x; }; S s={,}; void main() {}\n"}) {
    const auto invalid = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}
}  // namespace glsl_initializers
