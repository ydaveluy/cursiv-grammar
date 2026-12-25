#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "tl/CoreServices.hpp"
#include "tl/ast.hpp"

namespace audit_regressions {
inline std::string shape(const tl::ast::Proposition* node) {
  namespace a = tl::ast;
  if (cursiv::ast_cast<a::Missing>(node)) return "?";
  if (cursiv::ast_cast<a::Bottom>(node)) return "⊥";
  if (const auto* n = cursiv::ast_cast<a::AtomicProp>(node))
    return std::string(n->name);
  if (const auto* n = cursiv::ast_cast<a::Group>(node)) return shape(n->inner);
  if (const auto* n = cursiv::ast_cast<a::Not>(node))
    return "!(" + shape(n->operand) + ")";
  if (const auto* n = cursiv::ast_cast<a::TenseOp>(node))
    return std::string(n->tense == a::Tense::always ? "G(" : "H(") +
           shape(n->operand) + ")";
  if (const auto* n = cursiv::ast_cast<a::Or>(node))
    return "(" + shape(n->left) + "∨" + shape(n->right) + ")";
  return "null";
}
inline void run() {
  const auto language =
      cursiv::createLanguage<tl::TlCoreServices, tl::TlSharedCoreServices,
                             tl::install_core_module>();
  struct Case {
    const char* text;
    const char* expected;
    std::size_t missing;
  };
  for (const Case c : {Case{"", "?", 1},
                       {"()", "?", 1},
                       {"⌐", "!(?)", 1},
                       {"G", "G(?)", 1},
                       {"H", "H(?)", 1},
                       {"∨", "(?∨?)", 2},
                       {"p∨", "(p∨?)", 1},
                       {"∨p", "(?∨p)", 1},
                       {"p∨q∨r", "((p∨q)∨r)", 0},
                       {"Gp∨q", "G((p∨q))", 0},
                       {"p∨Gq", "(p∨G(q))", 0},
                       {"Gp∨Hq∨r", "G((p∨H((q∨r))))", 0},
                       {"⌐Gp∨q", "!(G((p∨q)))", 0},
                       {"G⌐p∨q", "G((!(p)∨q))", 0},
                       {"(Gp)∨q", "(G(p)∨q)", 0},
                       {"⌐(p∨q)", "!((p∨q))", 0}}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, c.text);
    const auto* root = cursiv::ast_cast<tl::ast::Formula>(parsed.value);

    REQUIRE(root);
    CHECK(shape(root->value) == c.expected);
    const auto validation =
        cursiv::test::validationHelper(language.language, c.text);
    REQUIRE(validation.diagnostics.size() == c.missing);
    for (const auto& d : validation.diagnostics) {
      REQUIRE(d.code);
      REQUIRE(d.code->isString());
      CHECK(d.code->string() == "tl.operand");
      CHECK(d.range.begin == d.range.end);
    }
  }
}
}  // namespace audit_regressions
