#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "solidity/CoreServices.hpp"
#include "solidity/ast.hpp"
namespace native_followup {
inline void run() {
  const auto language =
      cursiv::createLanguage<solidity::SolidityCoreServices,
                             solidity::SoliditySharedCoreServices,
                             solidity::install_core_module>();
  const auto& parser = *language.language.parser;
  for (const auto source :
       {"contract contract {}", "contract switch {}", "contract int256 {}",
        "contract C { uint return; }",
        "contract C { function f() public { assembly { let x := a . slot } } }",
        "contract C { function f() public { assembly { let if := 1 } } }"}) {
    const auto r = parser.parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  const auto r = cursiv::test::expectCleanParse(
      parser,
      "contract C { function f() public { assembly { "
      "let contract := 1 function public(x) -> y { y := x } "
      "let a := true let b := false let c := 0xFF let d := hex\"abcd\" "
      "let z := public(contract) let dotted.name := a.if } throw; } } contract "
      "layout {} contract class {}");

  bool trueValue = false, falseValue = false, soft = false, path = false,
       throwStmt = false;
  for (const auto* node : r.nodes()) {
    throwStmt |= cursiv::ast_cast<solidity::ast::ThrowStmt>(node) != nullptr;
    if (const auto* literal =
            cursiv::ast_cast<solidity::ast::YulLiteral>(node)) {
      trueValue |= literal->text == "true";
      falseValue |= literal->text == "false";
    }
    if (const auto* expr = cursiv::ast_cast<solidity::ast::YulPathExpr>(node))
      path |= expr->path == "a.if";
    if (const auto* decl =
            cursiv::ast_cast<solidity::ast::YulVariableDeclaration>(node))
      soft |= decl->variables.size() == 1 && decl->variables[0] == "contract";
  }
  REQUIRE(trueValue);
  REQUIRE(falseValue);
  REQUIRE(soft);
  REQUIRE(path);
  CHECK(throwStmt);
}
}  // namespace native_followup
