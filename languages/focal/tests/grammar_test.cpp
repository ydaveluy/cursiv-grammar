// The smoke test of the language: parse every file under example/ and check
// each one comes out clean -- no repaired input, no diagnostics, the right
// root type.

#include <filesystem>
#include <string>

#include "command_families.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "focal/CoreServices.hpp"
#include "focal/ast.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<focal::FocalCoreServices,
                               focal::FocalSharedCoreServices,
                               focal::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "01.01 SET X=-1.5\n");

    const auto* program = audit_result.valueAs<focal::ast::Program>();
    REQUIRE(program);
    REQUIRE(program->statements.size() == 1);
    const auto* command = cursiv::ast_cast<focal::ast::SetCommand>(
        program->statements[0]->command);
    const auto* value =
        command ? cursiv::ast_cast<focal::ast::NumberLiteral>(command->value)
                : nullptr;
    REQUIRE(value);
    CHECK(value->value == -1.5);
  }

  const auto language = cursiv::createLanguage<focal::FocalCoreServices,
                                               focal::FocalSharedCoreServices,
                                               focal::install_core_module>();
  focal_commands::run(language.language);

  {
    const std::string source =
        "01.01 FOR A=1,2,9;TYPE A\n"
        "01.02 FOR B=1,9;TYPE B\n"
        "01.03 FOR C=1;TYPE C\n"
        "01.04 SET X=X/2*Y+2*3^2\n"
        "01.05 TYPE FSIN(1E2)\n"
        "01.06 IF (X)1.8\n"
        "01.07 IF (X)1.8,1.9\n"
        "01.08 C a native short comment\n"
        "01.09 ASK X,Y,Z\n"
        "01.10 TYPE X!\n"
        "01.11 DO;SET X(2)=FRAN();WRITE ALL;GO\n"
        "01.12 TYPE %,1,%5,2,%5.2,3,$\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* program = result.valueAs<focal::ast::Program>();

    REQUIRE(program);
    REQUIRE(program->statements.size() == 12);
    const auto loop = [&](std::size_t i) {
      return cursiv::ast_cast<focal::ast::ForCommand>(
          program->statements[i]->command);
    };
    const auto number = [](const focal::ast::Expression* e, double value) {
      const auto* n = cursiv::ast_cast<focal::ast::NumberLiteral>(e);
      return n && n->value == value;
    };
    REQUIRE(loop(0));
    REQUIRE(number(loop(0)->from, 1));
    REQUIRE(number(loop(0)->step, 2));
    REQUIRE(number(loop(0)->to, 9));
    REQUIRE(loop(1));
    REQUIRE(!loop(1)->step);
    REQUIRE(number(loop(1)->to, 9));
    REQUIRE(loop(2));
    REQUIRE(!loop(2)->step);
    REQUIRE(!loop(2)->to);
    const auto* set = cursiv::ast_cast<focal::ast::SetCommand>(
        program->statements[3]->command);
    const auto* sum =
        set ? cursiv::ast_cast<focal::ast::BinaryExpression>(set->value)
            : nullptr;
    const auto* division =
        sum ? cursiv::ast_cast<focal::ast::BinaryExpression>(sum->left)
            : nullptr;
    const auto* denominator =
        division
            ? cursiv::ast_cast<focal::ast::BinaryExpression>(division->right)
            : nullptr;
    const auto* multiplication =
        sum ? cursiv::ast_cast<focal::ast::BinaryExpression>(sum->right)
            : nullptr;
    const auto* power = multiplication
                            ? cursiv::ast_cast<focal::ast::BinaryExpression>(
                                  multiplication->right)
                            : nullptr;
    REQUIRE(sum);
    CHECK(sum->op == focal::ast::Operator::add);
    REQUIRE(division);
    CHECK(division->op == focal::ast::Operator::divide);
    REQUIRE(denominator);
    CHECK(denominator->op == focal::ast::Operator::multiply);
    REQUIRE(multiplication);
    CHECK(multiplication->op == focal::ast::Operator::multiply);
    REQUIRE(power);
    CHECK(power->op == focal::ast::Operator::power);
    const auto* type = cursiv::ast_cast<focal::ast::TypeCommand>(
        program->statements[4]->command);
    const auto* expr =
        type && type->items.size() == 1
            ? std::get_if<focal::ast::Expression*>(&type->items[0])
            : nullptr;
    const auto* call =
        expr ? cursiv::ast_cast<focal::ast::BuiltinCall>(*expr) : nullptr;
    REQUIRE(call);
    CHECK(call->name == "FSIN");
    REQUIRE(number(call->arg, 100));
    const auto* one = cursiv::ast_cast<focal::ast::IfCommand>(
        program->statements[5]->command);
    const auto* two = cursiv::ast_cast<focal::ast::IfCommand>(
        program->statements[6]->command);
    REQUIRE(one);
    REQUIRE(one->negative);
    REQUIRE(!one->zero);
    REQUIRE(!one->positive);
    REQUIRE(two);
    REQUIRE(two->zero);
    REQUIRE(!two->positive);
    const auto* ask = cursiv::ast_cast<focal::ast::AskCommand>(
        program->statements[8]->command);
    const auto* print = cursiv::ast_cast<focal::ast::TypeCommand>(
        program->statements[9]->command);
    REQUIRE(ask);
    REQUIRE(ask->pairs.size() == 1);
    REQUIRE(ask->pairs[0]->variables.size() == 3);
    CHECK(ask->pairs[0]->prompt.empty());
    REQUIRE(print);
    REQUIRE(print->items.size() == 2);
    REQUIRE(std::holds_alternative<focal::ast::BangRun>(print->items[1]));
    const auto* subroutine = cursiv::ast_cast<focal::ast::DoCommand>(
        program->statements[10]->command);
    const auto* indexed =
        subroutine ? cursiv::ast_cast<focal::ast::SetCommand>(subroutine->next)
                   : nullptr;
    const auto* random =
        indexed ? cursiv::ast_cast<focal::ast::BuiltinCall>(indexed->value)
                : nullptr;
    const auto* write =
        indexed ? cursiv::ast_cast<focal::ast::WriteCommand>(indexed->next)
                : nullptr;
    REQUIRE(subroutine);
    REQUIRE(!subroutine->target);
    REQUIRE(!subroutine->group);
    REQUIRE(indexed);
    REQUIRE(number(indexed->index, 2));
    REQUIRE(random);
    CHECK(random->name == "FRAN");
    REQUIRE(!random->arg);
    REQUIRE(write);
    REQUIRE(write->all);
    REQUIRE(cursiv::ast_cast<focal::ast::GotoCommand>(write->next));
    const auto* formats = cursiv::ast_cast<focal::ast::TypeCommand>(
        program->statements[11]->command);
    REQUIRE(formats);
    REQUIRE(formats->items.size() == 7);
    const auto* floating =
        std::get_if<focal::ast::FormatSpec*>(&formats->items[0]);
    const auto* fixed =
        std::get_if<focal::ast::FormatSpec*>(&formats->items[2]);
    const auto* decimal =
        std::get_if<focal::ast::FormatSpec*>(&formats->items[4]);
    REQUIRE(floating);
    REQUIRE(!(*floating)->hasWidth);
    REQUIRE(fixed);
    REQUIRE((*fixed)->hasWidth);
    REQUIRE(!(*fixed)->hasDecimals);
    CHECK((*fixed)->width == 5);
    REQUIRE(decimal);
    REQUIRE((*decimal)->hasDecimals);
    CHECK((*decimal)->decimals == 2);
    CHECK(
        std::holds_alternative<focal::ast::DumpVariables*>(formats->items[6]));
  }

  int checked = 0;
  // extras.focal lives beside this test, not in the corpus: it exercises
  // the abbreviations, builtins and grouping forms example1.focal does not.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".focal")
        continue;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<focal::ast::Program>();
      REQUIRE(root != nullptr);

      ++checked;
    }
  }
  CHECK(checked != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("focal_grammar_test");
}
