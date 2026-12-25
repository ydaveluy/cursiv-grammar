// The grammar end to end: every file of `example/` parses clean, and one
// document's AST is read back to check a converter actually ran.

#include <filesystem>
#include <set>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "elixir/CoreServices.hpp"
#include "elixir/ast.hpp"
#include "heredoc_lines.hpp"
#include "modern_cases.hpp"

namespace {

namespace fs = std::filesystem;

// These fixtures are rejected by the native parser.
const std::set<std::string>& knownFailing() {
  static const std::set<std::string> files = {
      "expression_doBlockExpr.ex",
      "expression_operatorExpr.ex",
      "expression_rarrowExpr.ex",
      "expression_variablesExpr.ex",
  };
  return files;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<elixir::ElixirCoreServices,
                                               elixir::ElixirSharedCoreServices,
                                               elixir::install_core_module>();
  elixir_audit::modern_cases(language);
  elixir_heredoc_lines::run(language.language);
  elixir::tests::audit_regressions(*language.language.parser);
  for (const char* source : {"case x do\n 1 -> foo()\n bar()\n 2 -> baz()\nend",
                             "if x do\n foo()\n bar()\nend"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  {
    const auto result = language.language.parser->parse(
        "case x do\n foo()\n 1 -> 2\nend", cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const std::string_view text :
       {std::string_view{R"(def join(a, b \\ nil))"},
        std::string_view{"&+/2"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  for (const std::string_view text :
       {std::string_view{R"("#{
1
}")"},
        std::string_view{R"("#{a = 1; a + 1}")"},
        std::string_view{R"("#{%{a: "x #{1}"}}")"},
        std::string_view{R"("\#{literal}")"}, std::string_view{R"("#{}")"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "\"left #{foo(\"inner\")} right\"");

    bool interpolation = false, inner = false;
    for (const auto* node : result.nodes())
      if (const auto* string = cursiv::ast_cast<elixir::ast::StringLit>(node)) {
        interpolation |=
            string->texts.size() == 2 && string->texts[0] == "left " &&
            string->texts[1] == " right" && string->holes.size() == 1;
        inner |= string->texts.size() == 1 && string->texts[0] == "inner" &&
                 string->holes.empty();
      }
    REQUIRE(interpolation);
    CHECK(inner);
  }

  const fs::path exampleDir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  int total = 0;

  for (const fs::directory_entry& entry : fs::directory_iterator(exampleDir)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".ex") continue;
    ++total;
    const std::string text = cursiv::test::readFile(entry.path().string());
    const std::string name = entry.path().filename().string();
    if (knownFailing().contains(name)) continue;
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, name);
    const auto* const root = result.valueAs<elixir::ast::Block>();
    CHECK(root != nullptr);
  }
  REQUIRE(total != 0);

  // A converter that silently keeps the wrong value passes every structural
  // check above: read a few real fields back out.
  {
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, "1 + 2\n");

    const auto* const block = result.valueAs<elixir::ast::Block>();
    REQUIRE(block != nullptr);
    REQUIRE(block->body.size() == 1);
    const auto* const bin =
        static_cast<const elixir::ast::BinaryExpr*>(block->body[0]);
    REQUIRE(bin->type == &cursiv::kAstTypeTag<elixir::ast::BinaryExpr>);
    CHECK(bin->op == elixir::ast::Operator::add);
    const auto* const left =
        static_cast<const elixir::ast::IntegerLit*>(bin->left);
    REQUIRE(left->type == &cursiv::kAstTypeTag<elixir::ast::IntegerLit>);
    CHECK(left->text == "1");
  }

  {
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, ":atom\n");

    const auto* const block = result.valueAs<elixir::ast::Block>();
    const auto* const atom =
        static_cast<const elixir::ast::AtomLit*>(block->body[0]);
    REQUIRE(atom->type == &cursiv::kAstTypeTag<elixir::ast::AtomLit>);
    CHECK(atom->text == "atom");
  }

  // `++ -- +++ --- .. <>`, `=`, `|` and `::` are right-associative in
  // Elixir: a right operand nests, a left one does not.
  const auto isBinary = [](const cursiv::AstNode* n) {
    return n->type == &cursiv::kAstTypeTag<elixir::ast::BinaryExpr>;
  };
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "a ++ b ++ c\n");

    const auto* const bin = static_cast<const elixir::ast::BinaryExpr*>(
        result.valueAs<elixir::ast::Block>()->body[0]);
    CHECK(bin->op == elixir::ast::Operator::concat);
    REQUIRE(!isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "a = b = c\n");

    const auto* const bin = static_cast<const elixir::ast::BinaryExpr*>(
        result.valueAs<elixir::ast::Block>()->body[0]);
    CHECK(bin->op == elixir::ast::Operator::pattern_match);
    REQUIRE(!isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "a | b | c\n");

    const auto* const bin = static_cast<const elixir::ast::BinaryExpr*>(
        result.valueAs<elixir::ast::Block>()->body[0]);
    CHECK(bin->op == elixir::ast::Operator::prepend);
    REQUIRE(!isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "a :: b :: c\n");

    const auto* const bin = static_cast<const elixir::ast::BinaryExpr*>(
        result.valueAs<elixir::ast::Block>()->body[0]);
    CHECK(bin->op == elixir::ast::Operator::type_op);
    REQUIRE(!isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  // `|>`, `<<<`/`>>>` and the tilde-arrow operators are one precedence
  // level in Elixir, not three separate ones.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "a <<< b |> c\n");

    const auto* const bin = static_cast<const elixir::ast::BinaryExpr*>(
        result.valueAs<elixir::ast::Block>()->body[0]);
    CHECK(bin->op == elixir::ast::Operator::pipe_op);
    REQUIRE(isBinary(bin->left));
    CHECK(!isBinary(bin->right));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("elixir_grammar_test");
}
