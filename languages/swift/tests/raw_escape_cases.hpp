#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "swift/CoreServices.hpp"
#include "swift/ast.hpp"

namespace swift_raw_escapes {

inline void run(const swift::SwiftCoreServices& services) {
  auto owned = [&](const cursiv::ParseResult& result) {
    if (!result.value) return false;
    bool valid = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        valid = false;
        return;
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            valid &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *result.value);
    return valid && seen.size() == result.nodes().size();
  };
  struct Case {
    std::string_view source;
    bool valid;
  };
  constexpr Case cases[] = {
      {"let s = #\"\\q\"#\n", true},
      {"let s = #\"a\\#nb\"#\n", true},
      {"let s = ##\"\\#q\"##\n", true},
      {"let s = ##\"\\##n\"##\n", true},
      {"let s = ##\"\\q\"##\n", true},
      {"let s = #\"\\#u{1F600}\"#\n", true},
      {"let s = #\"\\#u{0}\"#\n", true},
      {"let s = ##\"\\#u{D800}\"##\n", true},
      {"let s = #\"\\#\\\\#q\"#\n", false},
      {"let s = #\"a\\#\"#b\"#\n", true},
      {"let s = #\"\"\"\nline\\#\nnext\n\"\"\"#\n", true},
      {"let s = ##\"\"\"\n\\##u{1F600}\n\"\"\"##\n", true},
      {"let s = #\"\\#(1)\"#\n", true},
      {"let s = #\"\\#\\#(\"#\n", true},
      {"let s = #\"\\#q\"#\n", false},
      {"let s = ##\"\\##q\"##\n", false},
      {"let s = #\"\\##n\"#\n", false},
      {"let s = ##\"\\###n\"##\n", false},
      {"let s = #\"\\#u{D800}\"#\n", false},
      {"let s = #\"\\#u{110000}\"#\n", false},
      {"let s = #\"\\#u{000000000}\"#\n", false},
      {"let s = #\"\\#u{}\"#\n", false},
      {"let s = #\"\\#u{G}\"#\n", false},
      {"let s = #\"\\#u0061\"#\n", false},
      {"let s = #\"\\#u{123\"#\n", false},
      {"let s = ##\"\"\"\n\\##q\n\"\"\"##\n", false},
  };
  for (const auto& test : cases) {
    const auto parsed = cursiv::test::expectCleanParse(
        *services.parser, test.source, test.source);
    const swift::ast::RawStringLit* literal = nullptr;
    unsigned rawCount = 0;
    for (const auto* node : parsed.nodes())
      if (const auto* value =
              cursiv::ast_cast<swift::ast::RawStringLit>(node)) {
        literal = value;
        ++rawCount;
      }
    constexpr std::string_view prefix = "let s = ";
    auto spelling = test.source.substr(prefix.size());
    spelling.remove_suffix(1);  // Every fixture adds one final source newline.
    CHECK(literal && rawCount == 1 && literal->text == spelling &&
          owned(parsed));
    const auto validation =
        cursiv::test::validationHelper(services, std::string(test.source));
    bool escape = false;
    for (const auto& diagnostic : validation.diagnostics)
      escape |= diagnostic.code == "swift.string-escape";
    CHECK(test.valid ? validation.diagnostics.empty() : escape);
  }
}

}  // namespace swift_raw_escapes
