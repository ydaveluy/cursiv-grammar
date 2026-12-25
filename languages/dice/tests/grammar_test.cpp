// The smoke test of the language: build the container the way a workspace
// does, read the sample, and check the tree.

#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "dice/CoreServices.hpp"
#include "dice/ast.hpp"

namespace {

void the_sample_parses() {
  const std::string text = cursiv::test::readFile(CURSIV_SAMPLE);
  CHECK(!text.empty());

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<dice::DiceCoreServices,
                                               dice::DiceSharedCoreServices,
                                               dice::install_core_module>();

  dice_regressions(language.language);

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  // The sample is "(1d6+2)*3-1d4": tightest first, its root is the outermost
  // "-".
  const auto* const root = result.valueAs<dice::ast::BinaryNotation>();
  REQUIRE(root != nullptr);

  const auto& sub = *root;
  CHECK(sub.op == dice::ast::Operator::subtract);

  REQUIRE(sub.left != nullptr);
  REQUIRE(sub.left->type == &cursiv::kAstTypeTag<dice::ast::BinaryNotation>);
  const auto& product =
      *static_cast<const dice::ast::BinaryNotation*>(sub.left);
  CHECK(product.op == dice::ast::Operator::multiply);

  REQUIRE(sub.right != nullptr);
  REQUIRE(sub.right->type == &cursiv::kAstTypeTag<dice::ast::DiceRoll>);
  const auto& roll = *static_cast<const dice::ast::DiceRoll*>(sub.right);
  REQUIRE(!roll.negative);
  REQUIRE(roll.count.has_value());
  REQUIRE(*roll.count == "1");
  CHECK(roll.sides == "4");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_sample_parses();
  return cursiv::test::report("dice_grammar_test");
}
