// Constructs the six-file upstream corpus does not reach. Every file here is
// valid HyperTalk on its own, read as a scriptlet.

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

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_TEST_DIR))
    if (entry.path().extension() == ".hypertalk") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<hypertalk::HypertalkCoreServices,
                             hypertalk::HypertalkSharedCoreServices,
                             hypertalk::install_core_module>();

  bool sawIfElse = false;
  bool sawFindNumber = false;
  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<hypertalk::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;

    if (path.filename() == "if_else.hypertalk") {
      sawIfElse = true;
      // Four top-level statements: two single-line ifs (one with an else,
      // one without), then a nested if/else where `else` must bind to the
      // inner `if` -- the classic dangling-else, resolved by `commit`.
      REQUIRE(doc.items.size() == 4);
      const hypertalk::ast::TopItem* const outer = doc.items[3];
      REQUIRE(outer != nullptr);
      REQUIRE(outer->statement != nullptr);
      REQUIRE(outer->statement->type ==
              &cursiv::kAstTypeTag<hypertalk::ast::IfStmt>);
      const auto& outerIf =
          *static_cast<const hypertalk::ast::IfStmt*>(outer->statement);
      REQUIRE(!outerIf.hasElse);
      REQUIRE(outerIf.thenBody.size() == 1);
      REQUIRE(outerIf.thenBody[0]->type ==
              &cursiv::kAstTypeTag<hypertalk::ast::IfStmt>);
      const auto& innerIf =
          *static_cast<const hypertalk::ast::IfStmt*>(outerIf.thenBody[0]);
      REQUIRE(innerIf.hasElse);
    }

    if (path.filename() == "find_number.hypertalk") {
      sawFindNumber = true;
      // `find` takes a form word (`word`, `chars`, ...) or none, and `in`
      // opens the field; `the number of <object>` is the property, only the
      // counting forms (`cards`) are the function.
      namespace ast = hypertalk::ast;
      auto is = [](const cursiv::AstNode* node, const cursiv::AstTypeTag* tag) {
        return node != nullptr && node->type == tag;
      };
      REQUIRE(doc.items.size() == 6);
      const auto* const plain =
          static_cast<const ast::FindCmd*>(doc.items[0]->statement);
      REQUIRE(is(plain, &cursiv::kAstTypeTag<ast::FindCmd>));
      REQUIRE(plain->style == nullptr);
      REQUIRE(is(plain->what, &cursiv::kAstTypeTag<ast::NameRef>));
      REQUIRE(is(plain->field, &cursiv::kAstTypeTag<ast::FieldPartRef>));
      const auto* const formed =
          static_cast<const ast::FindCmd*>(doc.items[1]->statement);
      REQUIRE(is(formed, &cursiv::kAstTypeTag<ast::FindCmd>));
      REQUIRE(is(formed->style, &cursiv::kAstTypeTag<ast::NamedLit>));
      REQUIRE(is(formed->what, &cursiv::kAstTypeTag<ast::StringLit>));
      REQUIRE(is(formed->field, &cursiv::kAstTypeTag<ast::FieldPartRef>));
      const auto* const object =
          static_cast<const ast::PutCmd*>(doc.items[2]->statement);
      REQUIRE(is(object, &cursiv::kAstTypeTag<ast::PutCmd>));
      REQUIRE(object->values.size() == 1);
      REQUIRE(is(object->values[0], &cursiv::kAstTypeTag<ast::PropertyRef>));
      const auto* const counted =
          static_cast<const ast::PutCmd*>(doc.items[3]->statement);
      REQUIRE(is(counted, &cursiv::kAstTypeTag<ast::PutCmd>));
      REQUIRE(counted->values.size() == 1);
      REQUIRE(is(counted->values[0], &cursiv::kAstTypeTag<ast::FuncCall>));
      const auto* unscoped =
          cursiv::ast_cast<ast::FindCmd>(doc.items[4]->statement);
      REQUIRE(unscoped);
      REQUIRE(cursiv::ast_cast<ast::NameRef>(unscoped->what));
      REQUIRE(!unscoped->field);
      const auto* grouped =
          cursiv::ast_cast<ast::FindCmd>(doc.items[5]->statement);
      REQUIRE(grouped);
      REQUIRE(cursiv::ast_cast<ast::PropertyRef>(grouped->what));
      REQUIRE(cursiv::ast_cast<ast::FieldPartRef>(grouped->field));
    }
  }
  REQUIRE(sawIfElse);
  CHECK(sawFindNumber);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("hypertalk_coverage_test");
}
