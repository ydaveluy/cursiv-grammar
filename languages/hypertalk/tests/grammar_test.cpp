// The smoke test of the language: parse every file under example/, the way a
// workspace would build one, and read a few real field values back out.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "hypertalk/CoreServices.hpp"
#include "hypertalk/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

// Relational operators (<, contains, is a/an, is within, is in) bind
// tighter than equality operators (=, <>, is, is not): `a < b = c` is
// `(a<b)=c`, `a contains b is c` is `(a contains b) is c`.
void check_relational_tighter_than_equality(
    hypertalk::HypertalkCoreServices& language) {
  {
    const std::string text = "on m\n  put a < b = c\nend m\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.parser, text);

    const auto& doc =
        *static_cast<const hypertalk::ast::Document*>(result.value);
    const auto& put = *static_cast<const hypertalk::ast::PutCmd*>(
        doc.items[0]->handler->body[0]);
    const auto* const top =
        static_cast<const hypertalk::ast::BinaryExpr*>(put.values[0]);
    CHECK(top->op == hypertalk::ast::BinOp::Equal);
    REQUIRE(top->left->type ==
            &cursiv::kAstTypeTag<hypertalk::ast::BinaryExpr>);
    const auto* const left =
        static_cast<const hypertalk::ast::BinaryExpr*>(top->left);
    CHECK(left->op == hypertalk::ast::BinOp::Less);
  }
  {
    const std::string text = "on m\n  put a contains b is c\nend m\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.parser, text);

    const auto& doc =
        *static_cast<const hypertalk::ast::Document*>(result.value);
    const auto& put = *static_cast<const hypertalk::ast::PutCmd*>(
        doc.items[0]->handler->body[0]);
    const auto* const top =
        static_cast<const hypertalk::ast::BinaryExpr*>(put.values[0]);
    CHECK(top->op == hypertalk::ast::BinOp::IsEqual);
    REQUIRE(top->left->type ==
            &cursiv::kAstTypeTag<hypertalk::ast::BinaryExpr>);
    const auto* const left =
        static_cast<const hypertalk::ast::BinaryExpr*>(top->left);
    CHECK(left->op == hypertalk::ast::BinOp::Contains);
  }
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<hypertalk::HypertalkCoreServices,
                               hypertalk::HypertalkSharedCoreServices,
                               hypertalk::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "put 7 div 2 into x\n");

    bool found = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* b = cursiv::ast_cast<hypertalk::ast::BinaryExpr>(node))
        found = b->op == hypertalk::ast::BinOp::IntegerDivide;
    CHECK(found);
  }

  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".hypertalk") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<hypertalk::HypertalkCoreServices,
                             hypertalk::HypertalkSharedCoreServices,
                             hypertalk::install_core_module>();

  hypertalk_native_followup::run(language.language);

  check_relational_tighter_than_equality(language.language);

  bool sawSingleLine = false;
  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<hypertalk::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;

    // SingleLine.hypertalk is exactly `answer "Hi, how are you?" with "Fine"
    // or "Dandy"`: one top-level statement, an AnswerCmd with two buttons --
    // read the values back rather than trusting the structural check alone.
    if (path.filename() == "SingleLine.hypertalk") {
      sawSingleLine = true;
      REQUIRE(doc.items.size() == 1);
      const hypertalk::ast::TopItem* const item = doc.items[0];
      REQUIRE(item != nullptr);
      REQUIRE(item->statement != nullptr);
      REQUIRE(item->statement->type ==
              &cursiv::kAstTypeTag<hypertalk::ast::AnswerCmd>);
      const auto& answer =
          *static_cast<const hypertalk::ast::AnswerCmd*>(item->statement);
      REQUIRE(answer.prompt != nullptr);
      REQUIRE(answer.prompt->type ==
              &cursiv::kAstTypeTag<hypertalk::ast::StringLit>);
      const auto& prompt =
          *static_cast<const hypertalk::ast::StringLit*>(answer.prompt);
      CHECK(prompt.value == "Hi, how are you?");
      REQUIRE(answer.buttons.size() == 2);
      const auto& btn0 =
          *static_cast<const hypertalk::ast::StringLit*>(answer.buttons[0]);
      const auto& btn1 =
          *static_cast<const hypertalk::ast::StringLit*>(answer.buttons[1]);
      CHECK(btn0.value == "Fine");
      CHECK(btn1.value == "Dandy");
    }
  }
  CHECK(sawSingleLine);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("hypertalk_grammar_test");
}
