// The smoke test of the language: every file of example/ parses the way its
// corpus says it should, and a handful of real field values come back out of
// one document's AST -- a converter that silently drops a value would still
// leave the tree shape and `recovered()` right.

#include <filesystem>
#include <string>
#include <string_view>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "golang/CoreServices.hpp"
#include "golang/GolangGrammar.hpp"
#include "golang/ast.hpp"
#include "header_regressions.hpp"
#include "port_audit_cases.hpp"

namespace {

// examples/4733.go has no `package` clause at all, which Go requires.
bool expects_error(const std::filesystem::path& path) {
  return path.filename() == "4733.go";
}

template <class T>
T* as(golang::ast::Item* item) {
  if (item == nullptr || item->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<T*>(item);
}

void the_examples_parse() {
  for (std::string_view text :
       {"", "\"", R"("\")", R"("\u")", R"("\u123")", R"('\U0001')", R"('\x0')"})
    CHECK(!golang::checked_literal(text));
  {
    const auto audit_language =
        cursiv::createLanguage<golang::GolangCoreServices,
                               golang::GolangSharedCoreServices,
                               golang::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "package p\nvar x = 0x_FF\n");
  }

  const auto language = cursiv::createLanguage<golang::GolangCoreServices,
                                               golang::GolangSharedCoreServices,
                                               golang::install_core_module>();
  audit_regressions::run(*language.language.parser);
  port_audit_cases::run(*language.language.parser);
  go_header_regressions::run(*language.language.parser);

  for (const auto* source :
       {"func f(...int, bool) {}", "func f(a, b ...int) {}",
        "func f(a ...int, b bool) {}", "func f(a int, bool) {}",
        "func f() (a int, bool) {}", "type F func() (...int)", "func () M() {}",
        "func (a, b T) M() {}", "func (r ...T) M() {}"}) {
    const auto checked = cursiv::test::validationHelper(
        language.language, std::string("package p\n") + source + "\n");
    CHECK(!checked.diagnostics.empty());
  }
  for (const auto* source :
       {"func f(int, ...string,) {}", "func f(a, b int, c ...string) {}",
        "type F func(x int, y bool) (int, error)", "func (r *T,) M() {}",
        "func (T,) M() {}", "func (r T[A],) M() {}"}) {
    const auto checked = cursiv::test::validationHelper(
        language.language, std::string("package p\n") + source + "\n");
    CHECK(checked.diagnostics.empty());
  }

  int total = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".go") continue;
    ++total;
    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);

    if (expects_error(entry.path())) {
      CHECK((!result.diagnostics.empty() || result.cst().recovered()));
      continue;
    }

    CHECK(result.diagnostics.empty());
    CHECK(!result.cst().recovered());
    CHECK(result.value != nullptr &&
          result.value->type == &cursiv::kAstTypeTag<golang::ast::SourceFile>);
  }
  CHECK(total != 0);

  // Constructs the upstream corpus does not happen to exercise: generics and
  // their constraints, select, goto/labels, iota, method expressions and
  // values, all three range forms, local type declarations, and a few
  // multi-line layouts that automatic semicolon insertion must get right.
  int test_total = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".go") continue;
    ++test_total;
    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    CHECK(result.value != nullptr &&
          result.value->type == &cursiv::kAstTypeTag<golang::ast::SourceFile>);
  }
  CHECK(test_total != 0);

  // -- Field readback, on example.go: the classic prime-sieve program. ----
  const std::string text = cursiv::test::readFile(
      (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "example.go").string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  CHECK(result.value != nullptr &&
        result.value->type == &cursiv::kAstTypeTag<golang::ast::SourceFile>);
  if (result.value != nullptr &&
      result.value->type == &cursiv::kAstTypeTag<golang::ast::SourceFile>) {
    const auto& file =
        *static_cast<const golang::ast::SourceFile*>(result.value);
    CHECK(file.packageName == "main");
    CHECK(file.imports.size() == 1 && file.imports[0]->path == "\"fmt\"");

    const golang::ast::FuncDecl* sieve = nullptr;
    const golang::ast::FuncDecl* generate = nullptr;
    for (golang::ast::Item* decl : file.decls) {
      if (auto* f = as<golang::ast::FuncDecl>(decl)) {
        if (f->name == "sieve") sieve = f;
        if (f->name == "generate") generate = f;
      }
    }
    CHECK(generate != nullptr && generate->sig != nullptr &&
          generate->sig->params.size() == 1);
    if (generate != nullptr && generate->sig != nullptr &&
        generate->sig->params.size() == 1) {
      const golang::ast::Param& p = *generate->sig->params[0];
      CHECK(p.names.size() == 1 && p.names[0] == "ch");
      const auto* ch =
          p.type != nullptr &&
                  p.type->type == &cursiv::kAstTypeTag<golang::ast::ChannelType>
              ? static_cast<const golang::ast::ChannelType*>(p.type)
              : nullptr;
      CHECK(ch != nullptr && ch->sendOnly && !ch->recvOnly);
    }

    CHECK(sieve != nullptr && sieve->body != nullptr &&
          !sieve->body->stmts.empty());
    if (sieve != nullptr && sieve->body != nullptr &&
        !sieve->body->stmts.empty()) {
      const auto* first = as<golang::ast::ShortVarDecl>(sieve->body->stmts[0]);
      CHECK(first != nullptr && first->names.size() == 1 &&
            first->names[0] == "ch" && first->values.size() == 1);
      if (first != nullptr && first->names.size() == 1 &&
          first->names[0] == "ch" && first->values.size() == 1) {
        const auto* call =
            cursiv::ast_cast<golang::ast::CallExpr>(first->values[0]);
        const auto* name =
            call ? cursiv::ast_cast<golang::ast::Ident>(call->callee) : nullptr;
        const auto* type =
            call && call->args.size() == 1
                ? cursiv::ast_cast<golang::ast::TypeExpr>(call->args[0])
                : nullptr;
        CHECK(name && name->name == "make" && type &&
              cursiv::ast_cast<golang::ast::ChannelType>(type->type));
      }
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("golang_grammar_test");
}
