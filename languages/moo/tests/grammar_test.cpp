

#include "conditional_fork_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "moo/CoreServices.hpp"
#include "moo/ast.hpp"
#include "native_regressions.hpp"
// The smoke test of the language: every corpus document parses clean, and
// one is read back field by field to catch a converter that silently
// mismaps its value.

#include <string>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

const char* const kExamples[] = {
    "cupcake.moo", "dest.moo",   "drone.moo",  "ferry.moo",
    "hello.moo",   "strike.moo", "target.moo", "toy.moo",
};

// The document text and its ParseResult must outlive every read of the
// tree: both stay local to this function, never returned from a helper.
// Null when the tree holds no condition.
const moo::ast::Expr* if_cond(const cursiv::ParseResult& result) {
  if (result.value == nullptr) return nullptr;
  const auto& prog = *static_cast<const moo::ast::Prog*>(result.value);
  if (prog.declarations.empty()) return nullptr;
  const auto& decl =
      *static_cast<const moo::ast::ProgramDecl*>(prog.declarations[0]);
  if (decl.body.empty()) return nullptr;
  const auto& ifStmt = *static_cast<const moo::ast::IfStmt*>(decl.body[0]);
  return ifStmt.cond;
}

// LambdaMOO's parser.y gives && and || the same left-associative level:
// `1==2 || 3==4 && 5==6` is `((1==2)||(3==4))&&(5==6)`.
void check_condition_precedence(moo::MooCoreServices& language) {
  {
    const std::string text =
        "@program prog:run\nif (1==2 && 3==4)\n  return 1;\nendif\n.";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.parser, text);
    const auto* cond = if_cond(result);
    REQUIRE(cond != nullptr);
    const auto* top = static_cast<const moo::ast::BinaryExpr*>(cond);
    CHECK(top->op == moo::ast::Operator::logical_and);
    REQUIRE(top->left->type == &cursiv::kAstTypeTag<moo::ast::BinaryExpr>);
    const auto* left = static_cast<const moo::ast::BinaryExpr*>(top->left);
    CHECK(left->op == moo::ast::Operator::equal);
  }
  {
    const std::string text =
        "@program prog:run\nif (1==2 || 3==4 && 5==6)\n  return 1;\nendif\n.";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.parser, text);
    const auto* cond = if_cond(result);
    REQUIRE(cond != nullptr);
    const auto* top = static_cast<const moo::ast::BinaryExpr*>(cond);
    CHECK(top->op == moo::ast::Operator::logical_and);
    const auto* left = cursiv::ast_cast<moo::ast::BinaryExpr>(top->left);
    REQUIRE(left);
    CHECK(left->op == moo::ast::Operator::logical_or);
  }
  for (const auto* expression : {"2^3^4", "!1+2"}) {
    const std::string text = "@program prog:run\nif (" +
                             std::string(expression) + ")\nreturn 1;\nendif\n.";
    const auto result = cursiv::test::expectCleanParse(*language.parser, text);
    const auto* top = cursiv::ast_cast<moo::ast::BinaryExpr>(if_cond(result));
    REQUIRE(top);

    if (expression == std::string_view("2^3^4")) {
      const auto* right = cursiv::ast_cast<moo::ast::BinaryExpr>(top->right);
      CHECK(top->op == moo::ast::Operator::power);
      REQUIRE(right);
      CHECK(right->op == moo::ast::Operator::power);
    } else {
      CHECK(top->op == moo::ast::Operator::add);
      CHECK(cursiv::ast_cast<moo::ast::NotExpr>(top->left));
    }
  }
}

// Expression statements, scattering assignment, steps and calls on a call's
// result, computed names, index ranges and assignment as a value.
void check_expression_forms(moo::MooCoreServices& language) {
  const std::string text =
      "@program o:v\n\"a comment\";\n{a, ?b = 2, @c} = args;\n"
      "x = this:here().name;\ny = o.(k):(v)()[1..n];\nf(name = who);\n.";
  const auto result = cursiv::test::expectCleanParse(*language.parser, text);
  const auto& prog = *static_cast<const moo::ast::Prog*>(result.value);
  const auto& body =
      static_cast<const moo::ast::ProgramDecl*>(prog.declarations[0])->body;
  REQUIRE(body.size() == 5);

  const auto* comment = cursiv::ast_cast<moo::ast::CommandStmt>(body[0]);
  REQUIRE(comment);
  CHECK(cursiv::ast_cast<moo::ast::StringLit>(
      std::get<moo::ast::Expr*>(comment->command)));

  const auto* scatter = cursiv::ast_cast<moo::ast::AssignStmt>(body[1]);
  REQUIRE(scatter);
  const auto* items = cursiv::ast_cast<moo::ast::Scatter>(scatter->target);
  REQUIRE(items && items->items.size() == 3);
  CHECK(items->items[1]->optional && items->items[1]->fallback);
  CHECK(items->items[2]->rest && items->items[2]->name == "c");

  const auto* member = cursiv::ast_cast<moo::ast::AssignStmt>(body[2]);
  REQUIRE(member);
  const auto* name = cursiv::ast_cast<moo::ast::Property>(member->value);
  REQUIRE(name && name->path.size() == 1);
  CHECK(cursiv::ast_cast<moo::ast::VerbCall>(name->object));

  const auto* indexed = cursiv::ast_cast<moo::ast::AssignStmt>(body[3]);
  REQUIRE(indexed);
  const auto* range = cursiv::ast_cast<moo::ast::Property>(indexed->value);
  REQUIRE(range && range->path.size() == 1);
  CHECK(cursiv::ast_cast<moo::ast::RangeIndex>(
      std::get<moo::ast::Expr*>(range->path[0])));
  const auto* call = cursiv::ast_cast<moo::ast::VerbCall>(range->object);
  CHECK(call && call->verbExpr && call->verb.empty());

  const auto* named = cursiv::ast_cast<moo::ast::CommandStmt>(body[4]);
  REQUIRE(named);
  const auto* function = cursiv::ast_cast<moo::ast::FuncCall>(
      std::get<moo::ast::Expr*>(named->command));
  CHECK(function && cursiv::ast_cast<moo::ast::AssignExpr>(function->args[0]));

  const auto alias = cursiv::test::expectCleanParse(
      *language.parser, "@addalias b, c to \"Feature\":a\n");
  const auto& commands = *static_cast<const moo::ast::Prog*>(alias.value);
  const auto* verb = cursiv::ast_cast<moo::ast::VerbCall>(
      static_cast<const moo::ast::AddAliasDecl*>(commands.declarations[0])
          ->target);
  CHECK(verb && verb->verb == "a");

  for (const std::string source :
       {"@program o:v\n{$a, b} = x;\n.", "@program o:v\nf():b;\n.",
        "@program o:v\nx:$b();\n."}) {
    const auto refused = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!refused.accepted || refused.cst().recovered());
  }
}

// A `;` alone builds nothing, and an expression after the parentheses of a
// header belongs to the body.
void check_empty_statements(moo::MooCoreServices& language) {
  const std::string text =
      "@program o:v\nif (a) ; endif;\nfor i in (l) -i; ; endfor\n"
      "try f(); except e (E_PERM); g(); endtry\n.";
  const auto result = cursiv::test::expectCleanParse(*language.parser, text);
  const auto& prog = *static_cast<const moo::ast::Prog*>(result.value);
  const auto& body =
      static_cast<const moo::ast::ProgramDecl*>(prog.declarations[0])->body;
  REQUIRE(body.size() == 3);

  const auto* branch = cursiv::ast_cast<moo::ast::IfStmt>(body[0]);
  CHECK(branch && branch->thenBody.empty());

  const auto* loop = cursiv::ast_cast<moo::ast::ForStmt>(body[1]);
  REQUIRE(loop && loop->body.size() == 1);
  CHECK(cursiv::ast_cast<moo::ast::Property>(loop->iterable));

  const auto* attempt = cursiv::ast_cast<moo::ast::TryStmt>(body[2]);
  REQUIRE(attempt && attempt->clauses.size() == 1);
  CHECK(attempt->clauses[0]->variable == "e" &&
        attempt->clauses[0]->codes.size() == 1 &&
        attempt->clauses[0]->body.size() == 1);
}

void check_rest_targets(moo::MooCoreServices& language) {
  cursiv::test::expectError(cursiv::test::validationHelper(
                                language, "@program o:v\n{@a, b, @c} = x;\n."),
                            "Only one '@' target may stand in an assignment.");
  cursiv::test::expectNoIssues(cursiv::test::validationHelper(
      language, "@program o:v\n{a, ?b, @c} = x;\n."));
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<moo::MooCoreServices, moo::MooSharedCoreServices,
                             moo::install_core_module>();
  cursiv::test::expectCleanParse(
      *language.language.parser,
      "@program o:v\nwhile (1)\nx = 1;\nendwhile\n.");
  cursiv::test::expectCleanParse(*language.language.parser,
                                 "@program o:v\nreturn $x;\n.");
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        ";disabled client command\n@program o:v\nx=1; y=2;\n.");

    const auto* doc = r.valueAs<moo::ast::Prog>();
    const auto* program =
        doc && doc->declarations.size() == 1
            ? cursiv::ast_cast<moo::ast::ProgramDecl>(doc->declarations[0])
            : nullptr;
    REQUIRE(program);
    CHECK(program->body.size() == 2);
  }
  cursiv::test::expectCleanParse(
      *language.language.parser,
      "@program o:v\nif (1) endif\nwhile (0) endwhile\nreturn time();\n.");
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<moo::MooCoreServices, moo::MooSharedCoreServices,
                             moo::install_core_module>();

  moo_conditional_fork_cases::run(language.language);

  moo_native::run(*language.language.parser);

  {
    const std::string source =
        R"MOO(@program hello:run
x = {325.0, 325., 3.25e2, 0.325E3, .0325e+4, 32500e-2};
s = "His name was \"Leroy\" and \\.";
.)MOO";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = result.valueAs<moo::ast::Prog>();

    REQUIRE(root);
    REQUIRE(root->declarations.size() == 1);
    const auto* program =
        cursiv::ast_cast<moo::ast::ProgramDecl>(root->declarations[0]);
    REQUIRE(program);
    REQUIRE(program->body.size() == 2);
    const auto* numbers =
        cursiv::ast_cast<moo::ast::AssignStmt>(program->body[0]);
    const auto* list =
        numbers ? cursiv::ast_cast<moo::ast::ListExpr>(numbers->value)
                : nullptr;
    REQUIRE(list);
    REQUIRE(list->items.size() == 6);
    for (const auto* item : list->items) {
      const auto* number = cursiv::ast_cast<moo::ast::RealLit>(item);
      REQUIRE(number);
      CHECK(number->value == 325.0);
    }
    const auto* assignment =
        cursiv::ast_cast<moo::ast::AssignStmt>(program->body[1]);
    const auto* string =
        assignment ? cursiv::ast_cast<moo::ast::StringLit>(assignment->value)
                   : nullptr;
    REQUIRE(string);
    CHECK(string->value == "His name was \"Leroy\" and \\.");
  }

  for (const auto* source : {"@programhello:run\nreturn 1;\n.", "@kidsfoo"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  check_condition_precedence(language.language);
  check_expression_forms(language.language);
  check_empty_statements(language.language);
  check_rest_targets(language.language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<moo::ast::Prog>();
    REQUIRE(root != nullptr);

    const auto& prog = *root;
    CHECK(!prog.declarations.empty());
  }

  // features.moo covers the constructs the corpus never uses: try/while/do,
  // the relop chain, the declarations with no corpus example.
  {
    const std::string text = cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<moo::ast::Prog>();
    CHECK(root != nullptr);
  }

  // hello.moo, read back field by field.
  const std::string helloText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/hello.moo");
  CHECK(!helloText.empty());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, helloText, "hello.moo");
  REQUIRE(result.value);
  const auto& prog = *static_cast<const moo::ast::Prog*>(result.value);
  REQUIRE(prog.declarations.size() == 1);

  REQUIRE(prog.declarations[0]->type ==
          &cursiv::kAstTypeTag<moo::ast::ProgramDecl>);
  const auto& decl =
      *static_cast<const moo::ast::ProgramDecl*>(prog.declarations[0]);
  CHECK(decl.object == "hello");
  CHECK(decl.verb == "run");
  REQUIRE(decl.body.size() == 1);

  const auto& cmd = *static_cast<const moo::ast::CommandStmt*>(decl.body[0]);
  const auto* const* const value = std::get_if<moo::ast::Expr*>(&cmd.command);
  REQUIRE(value != nullptr);
  const auto* const callPtr = cursiv::ast_cast<moo::ast::VerbCall>(*value);
  REQUIRE(callPtr != nullptr);
  const moo::ast::VerbCall& call = *callPtr;
  const auto* const target = cursiv::ast_cast<moo::ast::Property>(call.target);
  REQUIRE(target != nullptr);
  CHECK(target->base == "player");
  CHECK(call.verb == "tell");
  REQUIRE(call.args.size() == 1);

  REQUIRE(call.args[0]->type == &cursiv::kAstTypeTag<moo::ast::StringLit>);
  const auto& arg = *static_cast<const moo::ast::StringLit*>(call.args[0]);
  CHECK(arg.value == "Hello to the world of MOO!");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("moo_grammar_test");
}
