// The grammar's smoke test: every document of tests/ parses clean, with
// the root type the grammar builds. The upstream corpus ships no examples/
// at all, so every document is this port's own.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "infosapient/ast.hpp"
#include "infosapient/generated/Infosapient/Module.hpp"

namespace {

namespace ast = infosapient::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      infosapient::generated::Infosapient::createParser();
  return *p;
}

std::vector<std::filesystem::path> examples() {
  std::vector<std::filesystem::path> paths;
  for (const auto& entry : std::filesystem::directory_iterator(CURSIV_TEST_DIR))
    if (entry.path().extension() == ".infosapient")
      paths.push_back(entry.path());
  return paths;
}

void corpus() {
  const std::vector<std::filesystem::path> paths = examples();
  CHECK(!paths.empty());
  for (const std::filesystem::path& path : paths) {
    const std::string src = cursiv::test::readFile(path.string());
    CHECK(!src.empty());

    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(engine(), src, path.filename().string());

    const auto* const root = r.valueAs<ast::ConditionalRule>();
    CHECK(root != nullptr);
  }
}

void the_sample_parses() {
  {
    const auto result = cursiv::test::expectCleanParse(
        engine(),
        "Native if temperature is very 5.0 and humidity are decreased "
        "then alarm is must 0.9 else alarm is slightly 0.1;");
    const auto* rule = result.valueAs<ast::ConditionalRule>();
    const auto* premise =
        rule ? cursiv::ast_cast<ast::LogicalExpr>(rule->premise) : nullptr;
    const auto* left =
        premise ? cursiv::ast_cast<ast::AttribClause>(premise->left) : nullptr;
    const auto* right =
        premise ? cursiv::ast_cast<ast::AttribClause>(premise->right) : nullptr;

    CHECK(rule && rule->name == "Native" && premise &&
          premise->op == ast::LogicalOperator::and_ && left && right);
    CHECK(left && left->subject == "temperature" && !left->plural &&
          left->hedges.size() == 1 && left->hedges[0] == ast::Hedge::very &&
          std::get_if<double>(&left->value) &&
          std::get<double>(left->value) == 5.0);
    CHECK(right && right->plural &&
          std::get_if<ast::Restriction>(&right->value) &&
          std::get<ast::Restriction>(right->value) ==
              ast::Restriction::decreased);
    const auto* consequent = rule ? rule->consequent : nullptr;
    CHECK(consequent && consequent->thenClause && consequent->elseClause &&
          consequent->thenClause->hedges.size() == 1 &&
          consequent->thenClause->hedges[0] == ast::Hedge::must &&
          consequent->elseClause->hedges.size() == 1 &&
          consequent->elseClause->hedges[0] == ast::Hedge::slightly &&
          consequent->thenClause->parent == consequent &&
          consequent->elseClause->parent == consequent && premise && left &&
          right && premise->parent == rule && left->parent == premise &&
          right->parent == premise);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        engine(), "R if a s x and (b s y or c s z) then d s v;");

    const auto* rule = cursiv::ast_cast<ast::ConditionalRule>(result.value);
    const auto* outer =
        rule ? cursiv::ast_cast<ast::LogicalExpr>(rule->premise) : nullptr;
    CHECK(outer && cursiv::ast_cast<ast::LogicalExpr>(outer->right));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_sample_parses();
  corpus();
  return cursiv::test::report("infosapient_grammar_test");
}
