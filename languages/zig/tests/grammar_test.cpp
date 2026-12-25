#include "audit_regressions.hpp"
#include "modern_cases.hpp"
#include "native_followup.hpp"
// The grammar itself: every document in example/ parses clean (one is
// deliberately broken and must not), and one document's fields read back
// the values the source actually wrote.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "zig/CoreServices.hpp"
#include "zig/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<zig::ZigCoreServices, zig::ZigSharedCoreServices,
                             zig::install_core_module>();
  zig_audit::modern_cases(language.language);
  zig_native_followup::run(language.language);

  // decls.zig, control.zig and misc.zig live beside this test, not in the
  // corpus; invalid.zig is deliberately broken and read separately below.
  int total = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".zig") continue;
      if (entry.path() == std::filesystem::path(CURSIV_INVALID_SAMPLE))
        continue;
      ++total;
      const std::string name = entry.path().filename().string();
      const std::string text = cursiv::test::readFile(entry.path().string());
      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      CHECK(result.value->type ==
            &cursiv::kAstTypeTag<zig::ast::ContainerMembers>);
    }
  }
  REQUIRE(total >= 5);

  // A deliberately invalid document, kept beside this test rather than in
  // example/: its diagnostic is required, not merely tolerated, so a later
  // change that stops reporting it fails here too.
  {
    const std::string text = cursiv::test::readFile(CURSIV_INVALID_SAMPLE);
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }

  // Field readback: f1.zig's first declaration is `///doc comment` over
  // `const v = "";` -- a converter that silently dropped a value would still
  // pass every check above.
  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "f1.zig").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<zig::ast::ContainerMembers>();
    REQUIRE(root != nullptr);
    REQUIRE(root->members.size() == 3);
    const auto* const first =
        static_cast<const zig::ast::Decl*>(root->members[0]);
    REQUIRE(first->type == &cursiv::kAstTypeTag<zig::ast::Decl>);
    REQUIRE(first->docComment);
    CHECK(*first->docComment == "///doc comment");
    REQUIRE(first->varDecl != nullptr);
    const zig::ast::VarDeclProto* const proto = first->varDecl->proto;
    REQUIRE(proto != nullptr);
    CHECK(proto->name == "v");
    REQUIRE(proto->isConst);
    REQUIRE(first->varDecl->value != nullptr);
    CHECK(first->varDecl->value->type ==
          &cursiv::kAstTypeTag<zig::ast::StringLiteral>);
  }

  // f2.zig: a statement without `comptime` is no ComptimeStmt; the inner
  // while's body is the assignment, the for is a statement of its own.
  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "f2.zig").string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto* const root = result.valueAs<zig::ast::ContainerMembers>();
    const auto* const main =
        root == nullptr || root->members.empty()
            ? nullptr
            : static_cast<const zig::ast::Decl*>(root->members[0]);
    REQUIRE(main != nullptr);
    REQUIRE(main->body != nullptr);
    REQUIRE(main->body->statements.size() == 6);
    const auto& stmts = main->body->statements;
    for (std::size_t i = 0; i < 4; ++i)
      CHECK(stmts[i]->type == &cursiv::kAstTypeTag<zig::ast::VarDeclExprStmt>);
    const auto* const outer = static_cast<const zig::ast::Loop*>(stmts[4]);
    REQUIRE(outer->type == &cursiv::kAstTypeTag<zig::ast::Loop>);
    REQUIRE(outer->thenBranch->type == &cursiv::kAstTypeTag<zig::ast::Block>);
    const auto& inner =
        static_cast<const zig::ast::Block*>(outer->thenBranch)->statements;
    REQUIRE(inner.size() == 2);
    REQUIRE(inner[1]->type == &cursiv::kAstTypeTag<zig::ast::Loop>);
    REQUIRE(static_cast<const zig::ast::Loop*>(inner[1])->thenBranch->type ==
            &cursiv::kAstTypeTag<zig::ast::AssignExpr>);
    REQUIRE(stmts[5]->type == &cursiv::kAstTypeTag<zig::ast::Loop>);
    CHECK(static_cast<const zig::ast::Loop*>(stmts[5])->forPrefix != nullptr);
  }

  // An if-expression's else takes the whole expression after it.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "const y = if (a) b else c + 1;");
    const auto* const root = result.valueAs<zig::ast::ContainerMembers>();

    REQUIRE(root != nullptr);
    REQUIRE(root->members.size() == 1);
    const auto* const decl =
        static_cast<const zig::ast::Decl*>(root->members[0]);
    const auto* const value =
        decl->varDecl == nullptr ? nullptr : decl->varDecl->value;
    REQUIRE(value != nullptr);
    REQUIRE(value->type == &cursiv::kAstTypeTag<zig::ast::IfExpr>);
    CHECK(static_cast<const zig::ast::IfExpr*>(value)->elseBranch->type ==
          &cursiv::kAstTypeTag<zig::ast::BinaryExpr>);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("zig_grammar_test");
}
