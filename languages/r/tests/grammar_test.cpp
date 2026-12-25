

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "r/CoreServices.hpp"
#include "r/ast.hpp"
// The smoke test of the language: parse every file under example/, the way a
// workspace would build one, and read a few real field values back out of
// one document's AST.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "port_audit_cases.hpp"

namespace {

std::vector<std::filesystem::path> rFiles(const char* dir) {
  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry : fs::directory_iterator(dir))
    if (entry.path().extension() == ".R") files.push_back(entry.path());
  return files;
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<r::RCoreServices, r::RSharedCoreServices,
                             r::install_core_module>();
  for (const auto* source :
       {"a<b<c", "a<b==c", "a<b>c", "a<b<=c", "a==b<c", "a==b==c", "a!=b==c",
        "function(if)1", "for(if in x)1", "function(NULL)1", "``", "\"\\q\"",
        "\"\\x00\"", "\"\\400\"", "\"\\U00110000\"", "`\\u0041`",
        "\"\\x41\\u0042\""}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto* source :
       {"function(x,x)1", "(x)::y", "f()::x", "x$y::z", "_", "x |> _",
        "x |> f(_)", "x |> f(y=_,z=_)", "x |> f(y=g(z=_))", "x |> f(y=_$a)",
        "x |> function(a)a", "if(x=1)y", "f(x=1=2)", "function(x=1=2)x",
        "x[1=2]", "if(TRUE)1\nelse 2", "if(TRUE){1}\nelse{2}", "x=>f",
        "1 |> 2=>3"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }
  for (const auto* source :
       {"(a<b)<c", "function(...=1)1", "1=2", "if((x=1))y",
        "{if(TRUE)1\nelse 2}", "(if(TRUE)1\nelse 2)", "x |> f(y=_)", "x |> _$a",
        "x |> f(x |> g(y=_))", "x |> (function(a)a)()", "x::y$z",
        "\"x\"::\"y\"", "f(NULL=1)", "\"\\x1\"", "\"\\u{41}\"", "\"\\uD800\"",
        "Ⅰ <- 1", "TRUE١ <- 1",
        // Existing optional pipe-bind profile; native oracle enables its flag.
        "1 |> x => x + 1", "x |> a=>f(a)"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "for(`a b` in x) 1");
    const auto* p = parsed.valueAs<r::ast::Program>();
    const auto* f = p && p->body.size() == 1
                        ? cursiv::ast_cast<r::ast::ForExpr>(p->body[0])
                        : nullptr;

    REQUIRE(f);
    CHECK(f->var == "a b");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "Inf");
  }
}

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;
  const std::vector<fs::path> files = rFiles(CURSIV_EXAMPLE_DIR);
  REQUIRE(!files.empty());
  // Constructs the upstream corpus itself does not exercise (exponent,
  // `$`/`@`, `~`, every assignment arrow, hex/float/complex literals, the
  // `...`/`.` placeholders...): own documents, kept out of example/ so the
  // campaign's count of the upstream corpus stays exact.
  const std::vector<fs::path> fixtures = rFiles(CURSIV_TEST_DIR);
  REQUIRE(!fixtures.empty());

  const auto language =
      cursiv::createLanguage<r::RCoreServices, r::RSharedCoreServices,
                             r::install_core_module>();
  port_audit::run(*language.language.parser);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<r::ast::Program>();
    REQUIRE(root != nullptr);

    if (path.filename() == "Complete.R") {
      const auto& program = *root;
      REQUIRE(!program.body.empty());

      // Read real field values back: the first top-level statement is
      // `main <- function() {...}`, an assignment of a function definition.
      const r::ast::Expr* const first = program.body[0];
      REQUIRE(first != nullptr);
      REQUIRE(first->type == &cursiv::kAstTypeTag<r::ast::AssignExpr>);
      const auto& assign = *static_cast<const r::ast::AssignExpr*>(first);
      CHECK(assign.op == "<-");
      REQUIRE(assign.target != nullptr);
      REQUIRE(assign.target->type == &cursiv::kAstTypeTag<r::ast::Ident>);
      const auto& target = *static_cast<const r::ast::Ident*>(assign.target);
      CHECK(target.name == "main");
      REQUIRE(assign.value != nullptr);
      CHECK(assign.value->type == &cursiv::kAstTypeTag<r::ast::FunctionDef>);
    }
  }

  for (const fs::path& path : fixtures) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    CHECK(result.value != nullptr &&
          result.value->type == &cursiv::kAstTypeTag<r::ast::Program>);
  }

  // `?Syntax`'s three assignment tiers, tightest to loosest: `->`/`->>`
  // (left to right), `<-`/`<<-`/`:=` (right to left), `=` (right to left).
  // `a -> b <- c` reads `(a -> b) <- c`: `->` binds tighter, so it groups
  // its own operands before the looser `<-` sees them.
  {
    const std::string text = "a -> b <- c\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    REQUIRE(result.value != nullptr);
    const auto& program = *static_cast<const r::ast::Program*>(result.value);
    REQUIRE(!program.body.empty());
    REQUIRE(program.body[0]->type == &cursiv::kAstTypeTag<r::ast::AssignExpr>);
    const auto& root = *static_cast<const r::ast::AssignExpr*>(program.body[0]);
    CHECK(root.op == "<-");
    REQUIRE(root.target != nullptr);
    REQUIRE(root.target->type == &cursiv::kAstTypeTag<r::ast::AssignExpr>);
    CHECK(static_cast<const r::ast::AssignExpr*>(root.target)->op == "->");
  }

  // `f()` passes no argument (`gram.y`, `xxfuncall`); an omitted slot needs
  // a comma beside it, so `f(a,)` and `f(,)` hold two.
  {
    const auto argCount = [&](const std::string& text) -> int {
      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, text);
      const auto* program = result.valueAs<r::ast::Program>();
      if (program == nullptr || program->body.empty() ||
          program->body[0]->type != &cursiv::kAstTypeTag<r::ast::CallExpr>)
        return -1;
      return static_cast<int>(
          static_cast<const r::ast::CallExpr*>(program->body[0])->args.size());
    };
    CHECK(argCount("f()\n") == 0);
    CHECK(argCount("f(a)\n") == 1);
    CHECK(argCount("f(a,)\n") == 2);
    CHECK(argCount("f(,)\n") == 2);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("r_grammar_test");
}
