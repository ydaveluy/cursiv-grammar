

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "dnf_hook_cases.hpp"
#include "php/CoreServices.hpp"
#include "php/ast.hpp"
#include "port_audit_cases.hpp"
// The smoke test of the language: parse every file under example/, the way a
// workspace would build one.

#include <deque>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<php::PhpCoreServices, php::PhpSharedCoreServices,
                             php::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "<?php if (true) { ?>hello<?php } ?>");

    const auto* doc = r.valueAs<php::ast::Document>();
    const auto* phpBlock =
        doc && doc->items.size() == 1
            ? cursiv::ast_cast<php::ast::PhpBlock>(doc->items[0])
            : nullptr;
    const auto* conditional =
        phpBlock && phpBlock->items.size() == 1
            ? cursiv::ast_cast<php::ast::IfStmt>(phpBlock->items[0])
            : nullptr;
    const auto* block =
        conditional
            ? cursiv::ast_cast<php::ast::BlockStmt>(conditional->thenBranch)
            : nullptr;
    const auto* html =
        block && block->items.size() == 1
            ? cursiv::ast_cast<php::ast::InlineHtmlStmt>(block->items[0])
            : nullptr;
    REQUIRE(html);
    CHECK(html->text == "hello");
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "<?php $x = $a?->b;");

    const auto* doc = r.valueAs<php::ast::Document>();
    const auto* block =
        doc && doc->items.size() == 1
            ? cursiv::ast_cast<php::ast::PhpBlock>(doc->items[0])
            : nullptr;
    const auto* stmt =
        block && block->items.size() == 1
            ? cursiv::ast_cast<php::ast::ExprStmt>(block->items[0])
            : nullptr;
    const auto* assignment =
        stmt ? cursiv::ast_cast<php::ast::AssignExpr>(stmt->value) : nullptr;
    const auto* member =
        assignment ? cursiv::ast_cast<php::ast::MemberExpr>(assignment->value)
                   : nullptr;
    REQUIRE(member);
    CHECK(member->nullsafe);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "<?php $x = $a ?? $b ? $c : $d;");

    const auto* doc = r.valueAs<php::ast::Document>();
    const auto* block =
        doc && doc->items.size() == 1
            ? cursiv::ast_cast<php::ast::PhpBlock>(doc->items[0])
            : nullptr;
    const auto* stmt =
        block && block->items.size() == 1
            ? cursiv::ast_cast<php::ast::ExprStmt>(block->items[0])
            : nullptr;
    const auto* assignment =
        stmt ? cursiv::ast_cast<php::ast::AssignExpr>(stmt->value) : nullptr;
    const auto* conditional =
        assignment
            ? cursiv::ast_cast<php::ast::ConditionalExpr>(assignment->value)
            : nullptr;
    const auto* coalesce =
        conditional ? cursiv::ast_cast<php::ast::BinaryExpr>(conditional->cond)
                    : nullptr;
    REQUIRE(coalesce);
    CHECK(coalesce->op == "??");
  }
  // The PHP lexer allows [ \t]* after <<< in all three heredoc/nowdoc
  // forms. The gap belongs to the opener, not the converted string value.
  const auto heredoc_value = [&](std::string_view gap, std::string_view quote,
                                 std::string_view body, bool contentLine,
                                 std::string_view newline = "\n",
                                 std::string_view tag = "TAG") {
    const std::string input =
        "<?php $x = <<<" + std::string(gap) + std::string(quote) +
        std::string(tag) + std::string(quote) + std::string(newline) +
        std::string(body) + (contentLine ? std::string(newline) : "") +
        std::string(tag) + ";\n";
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, input);
    const auto* doc = r.valueAs<php::ast::Document>();
    const auto* block =
        doc && doc->items.size() == 1
            ? cursiv::ast_cast<php::ast::PhpBlock>(doc->items[0])
            : nullptr;
    const auto* stmt =
        block && block->items.size() == 1
            ? cursiv::ast_cast<php::ast::ExprStmt>(block->items[0])
            : nullptr;
    const auto* assignment =
        stmt ? cursiv::ast_cast<php::ast::AssignExpr>(stmt->value) : nullptr;
    const auto* literal =
        assignment ? cursiv::ast_cast<php::ast::StringLit>(assignment->value)
                   : nullptr;

    REQUIRE(literal);
    CHECK(literal->text == body);
  };
  for (const std::string_view gap :
       {"", " ", "\t", "  ", " \t", "\t\t", "\t \t  \t"})
    for (const std::string_view quote : {"", "\"", "'"})
      for (const std::string_view body :
           {"", "alpha\nbeta", "body with $name and quotes\"'"})
        heredoc_value(gap, quote, body, true);
  // No content line is needed: the opener's newline can also start the closer.
  for (const std::string_view gap : {"", " \t"})
    for (const std::string_view quote : {"", "\"", "'"})
      heredoc_value(gap, quote, "", false);
  // A tag prefix followed by another label byte stays inside the body.
  for (const std::string_view gap : {"", " \t"})
    for (const std::string_view quote : {"", "\"", "'"})
      for (const std::string_view body :
           {"TAGsuffix", "first\nTAGsuffix", "TAG_", "TAG9", "TAGé", "TAG€"})
        heredoc_value(gap, quote, body, true);
  // CRLF and CR are line breaks too; internal line endings stay unchanged.
  for (const std::string_view newline : {"\r\n", "\r"})
    for (const std::string_view gap : {"", " \t"})
      for (const std::string_view quote : {"", "\"", "'"}) {
        heredoc_value(gap, quote, "", false, newline);
        heredoc_value(gap, quote, "alpha" + std::string(newline) + "beta", true,
                      newline);
        heredoc_value(gap, quote, "a\r\nb\rc\nd", true, newline);
      }
  // PHP label bytes may also be non-ASCII, including multibyte UTF-8.
  for (const std::string_view tag : {"TÉG", "标签", "€"})
    for (const std::string_view quote : {"", "\"", "'"}) {
      heredoc_value(" \t", quote, "", false, "\n", tag);
      heredoc_value(" \t", quote, std::string(tag) + "suffix\nbody $name", true,
                    "\n", tag);
    }
}

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".php") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<php::PhpCoreServices, php::PhpSharedCoreServices,
                             php::install_core_module>();
  for (const auto source :
       {"<?php $a?:$b?:$c;", "<?php $a?$b:($c?$d:$e);", "<?php $a?$b?$c:$d:$e;",
        "<?php $a?1:$b=2;", "<?php $a<$b && $b<$c;",
        "<?php class C {public string $x {get => 'x';}}",
        "<?php $x=new #[A] readonly class {};", "<?php clone($o,['p'=>1]);"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source :
       {"<?php $a<$b<$c;", "<?php $a==$b==$c;", "<?php $a<=>$b==$c;",
        "<?php $a?$b:$c?$d:$e;", "<?php $a?:$b?$c:$d;", "<?php f(,);",
        "<?php function f(,){}", "<?php $a=[,];",
        "<?php class C {public int $x}",
        "<?php class C {public string $x {get => 'x';};}",
        "<?php class C {public string $x {get => 'x';},$y;}"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto source :
       {"<?php function if(){}", "<?php class if{}", "<?php enum if{}"}) {
    const auto r = cursiv::test::validationHelper(language.language, source);
    CHECK(!r.diagnostics.empty());
  }
  for (const auto source : {"<?php class C {function if(){} const match=1;}",
                            "<?php function readonly(){}"}) {
    const auto r = cursiv::test::validationHelper(language.language, source);
    CHECK(r.diagnostics.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "<?php $a=&$b;$x=new #[A] readonly class "
        "{};clone($o,['p'=>1]);$a?:$b?:$c;");
    bool reference = false, anonymous = false, clone = false,
         shortChain = false;
    for (const auto* node : r.nodes()) {
      if (const auto* n = cursiv::ast_cast<php::ast::AssignExpr>(node))
        reference |= n->byRef && n->op == "=";
      if (const auto* n = cursiv::ast_cast<php::ast::NewExpr>(node))
        anonymous |= n->anonClass && n->anonymousAttributes.size() == 1 &&
                     n->anonymousModifiers.size() == 1 &&
                     n->anonymousModifiers[0] == "readonly";
      if (const auto* n = cursiv::ast_cast<php::ast::CloneExpr>(node))
        clone |= n->callSyntax && n->args.size() == 2 && n->args[0]->value &&
                 n->args[1]->value;
      if (const auto* n = cursiv::ast_cast<php::ast::ConditionalExpr>(node))
        shortChain |= !n->thenValue &&
                      cursiv::ast_cast<php::ast::ConditionalExpr>(n->cond);
    }

    REQUIRE(reference);
    REQUIRE(anonymous);
    REQUIRE(clone);
    CHECK(shortChain);
  }

  port_audit_cases::run(*language.language.parser);
  dnf_hook_cases::run(language.language);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<php::ast::Document>();
    CHECK(root != nullptr);
  }

  // PHP 7.3's indented closer: the tag's line may start with blanks, in each
  // of the three heredoc/nowdoc forms.
  {
    const std::string text =
        "<?php\nfunction q($t) {\n    $sql = <<<SQL\n        SELECT *\n"
        "          FROM $t\n        SQL;\n    $raw = <<<'EOT'\n      raw\n"
        "    \tEOT;\n    return foo(<<<\"X\"\n        a\n        X, 1);\n}\n";
    cursiv::test::expectCleanParse(*language.language.parser, text);
  }

  // Precedence, checked at AST level: `<=>` is a peer of
  // `==`/`!=`/`===`/`!==`/`<>`, not its own tier between `??` and `?:`;
  // `print`'s operand reaches an assignment.
  {
    std::deque<std::string> kept_sources;
    std::deque<cursiv::ParseResult> kept_results;
    const auto stmt_of = [&](const std::string& stmt) -> const php::ast::Item* {
      kept_sources.push_back("<?php\n" + stmt + "\n");
      kept_results.push_back(cursiv::test::expectCleanParse(
          *language.language.parser, kept_sources.back(), stmt));
      const cursiv::ParseResult& result = kept_results.back();
      const auto* const doc =
          static_cast<const php::ast::Document*>(result.value);
      if (doc == nullptr || doc->items.empty() ||
          doc->items[0]->type != &cursiv::kAstTypeTag<php::ast::PhpBlock>)
        return nullptr;
      const auto* const block =
          static_cast<const php::ast::PhpBlock*>(doc->items[0]);
      return block->items.empty() ? nullptr : block->items[0];
    };
    const auto value_of =
        [&](const std::string& stmt) -> const php::ast::Expr* {
      const php::ast::Item* const item = stmt_of(stmt);
      if (item == nullptr ||
          item->type != &cursiv::kAstTypeTag<php::ast::ExprStmt>)
        return nullptr;
      return static_cast<const php::ast::ExprStmt*>(item)->value;
    };
    const auto binary = [](const php::ast::Expr* e,
                           const char* op) -> const php::ast::BinaryExpr* {
      const auto* const b =
          e != nullptr && e->type == &cursiv::kAstTypeTag<php::ast::BinaryExpr>
              ? static_cast<const php::ast::BinaryExpr*>(e)
              : nullptr;
      return b != nullptr && b->op == op ? b : nullptr;
    };

    // Equality and spaceship share a NON-associative native level.
    // Their nested AST is valid only with explicit grouping.
    {
      const auto* const eq = binary(value_of("($a <=> $b) == $c;"), "==");
      REQUIRE(eq != nullptr);
      CHECK(binary(eq->left, "<=>") != nullptr);
    }
    // `print $a = $b;` -- print's operand reaches an assignment.
    {
      const auto* const value = value_of("print $a = $b;");
      REQUIRE(value != nullptr);
      REQUIRE(value->type == &cursiv::kAstTypeTag<php::ast::PrintExpr>);
      const auto* const operand =
          static_cast<const php::ast::PrintExpr*>(value)->operand;
      REQUIRE(operand != nullptr);
      CHECK(operand->type == &cursiv::kAstTypeTag<php::ast::AssignExpr>);
    }
    // `-2 ** 2` is `-(2 ** 2)`: `**` binds tighter than unary minus.
    {
      const auto* const value = value_of("-2 ** 2;");
      REQUIRE(value != nullptr);
      REQUIRE(value->type == &cursiv::kAstTypeTag<php::ast::UnaryExpr>);
      const auto* const unary = static_cast<const php::ast::UnaryExpr*>(value);
      CHECK(unary->op == "-");
      CHECK(binary(unary->operand, "**") != nullptr);
    }
    // `!$a instanceof B` is `!($a instanceof B)`: `!` is looser than
    // `instanceof`.
    {
      const auto* const value = value_of("!$a instanceof B;");
      REQUIRE(value != nullptr);
      REQUIRE(value->type == &cursiv::kAstTypeTag<php::ast::UnaryExpr>);
      const auto* const unary = static_cast<const php::ast::UnaryExpr*>(value);
      CHECK(unary->op == "!");
      REQUIRE(unary->operand != nullptr);
      CHECK(unary->operand->type ==
            &cursiv::kAstTypeTag<php::ast::InstanceofExpr>);
    }
    // `$a = $b and $c` is `($a = $b) and $c`: assignment binds tighter
    // than `and`/`xor`/`or`.
    {
      const auto* const op = binary(value_of("$a = $b and $c;"), "and");
      REQUIRE(op != nullptr);
      REQUIRE(op->left != nullptr);
      CHECK(op->left->type == &cursiv::kAstTypeTag<php::ast::AssignExpr>);
    }
    // `$a ?? include 'x.php';` -- include/require reach every operand
    // position, including `??`'s.
    {
      const auto* const op = binary(value_of("$a ?? include 'x.php';"), "??");
      REQUIRE(op != nullptr);
      REQUIRE(op->right != nullptr);
      CHECK(op->right->type == &cursiv::kAstTypeTag<php::ast::IncludeExpr>);
    }
    {
      const auto* include = cursiv::ast_cast<php::ast::IncludeExpr>(
          value_of("include 'x.php' or die();"));
      REQUIRE(include);
      CHECK(binary(include->operand, "or"));
    }

    // Destructuring stores into an `ArrayExpr`; a slot skipped between two
    // commas holds no value.
    const auto list_of =
        [&](const std::string& stmt) -> const php::ast::ArrayExpr* {
      const auto* const e = value_of(stmt);
      if (e == nullptr || e->type != &cursiv::kAstTypeTag<php::ast::AssignExpr>)
        return nullptr;
      const auto* const target =
          static_cast<const php::ast::AssignExpr*>(e)->target;
      return target != nullptr &&
                     target->type == &cursiv::kAstTypeTag<php::ast::ArrayExpr>
                 ? static_cast<const php::ast::ArrayExpr*>(target)
                 : nullptr;
    };
    {
      const auto* const list = list_of("list($a) = $c;");
      REQUIRE(list != nullptr);
      REQUIRE(list->items.size() == 1);
      CHECK(list->items[0]->value != nullptr);
    }
    {
      const auto* const list = list_of("[, $b] = $c;");
      REQUIRE(list != nullptr);
      REQUIRE(list->items.size() == 2);
      REQUIRE(list->items[0]->value == nullptr);
      CHECK(list->items[1]->value != nullptr);
    }
    {
      const auto* const list = list_of("list($a, , $c, ) = $d;");
      REQUIRE(list != nullptr);
      REQUIRE(list->items.size() == 3);
      REQUIRE(list->items[1]->value == nullptr);
      CHECK(list->items[2]->value != nullptr);
    }
    // `foreach ($a as $k => $v)`: the key comes first.
    {
      const php::ast::Item* const item = stmt_of("foreach ($a as $k => $v) {}");
      REQUIRE(item != nullptr);
      REQUIRE(item->type == &cursiv::kAstTypeTag<php::ast::ForeachStmt>);
      const auto* const each = static_cast<const php::ast::ForeachStmt*>(item);
      const auto name = [](const php::ast::Expr* e) -> std::string_view {
        return e != nullptr && e->type == &cursiv::kAstTypeTag<php::ast::Var>
                   ? static_cast<const php::ast::Var*>(e)->name
                   : std::string_view{};
      };
      CHECK(name(each->key) == "$k");
      CHECK(name(each->value) == "$v");
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("php_grammar_test");
}
