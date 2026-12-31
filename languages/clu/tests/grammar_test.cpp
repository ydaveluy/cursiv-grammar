#include "converter_cases.hpp"
#include "representation_cases.hpp"
// The smoke test of the language: parse every file in example/, check each
// tree, and read a few real field values back out of one of them.

#include <filesystem>
#include <string>

#include "clu/CoreServices.hpp"
#include "clu/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void check_fields(const std::filesystem::path& dir) {
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();

  const std::filesystem::path file = dir / "bottles-133.clu";

  const std::string text = cursiv::test::readFile(file.string());
  CHECK(!text.empty());

  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, file.filename().string());

  const auto* const module = result.valueAs<clu::ast::Module>();
  REQUIRE(module != nullptr);
  REQUIRE(module->routines.size() == 1);
  REQUIRE(module->routines[0]->type == &cursiv::kAstTypeTag<clu::ast::Routine>);

  const auto& routine =
      *static_cast<const clu::ast::Routine*>(module->routines[0]);
  CHECK(routine.name == "start_up");
  CHECK(routine.endName == "start_up");
  REQUIRE(routine.ownVars.size() == 1);
  REQUIRE(!routine.ownVars[0]->decls.empty());
  REQUIRE(!routine.ownVars[0]->decls[0]->names.empty());
  CHECK(routine.ownVars[0]->decls[0]->names[0] == "po");
  REQUIRE(!routine.statements.empty());
  REQUIRE(routine.statements[0]->type ==
          &cursiv::kAstTypeTag<clu::ast::ForStmt>);

  const auto& loop =
      *static_cast<const clu::ast::ForStmt*>(routine.statements[0]);
  REQUIRE(loop.decls.size() == 1);
  REQUIRE(!loop.decls[0]->names.empty());
  CHECK(loop.decls[0]->names[0] == "i");
}

// `**` is right-associative (CLU Reference Manual, A.6.11, p.356): the only
// operator so marked, and the port's own infix table had it left.
void check_power_right_assoc() {
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      *language.language.parser,
      "p = proc ()\n    x: int := a + b ** c ** d\nend p\n");

  const auto* const module = r.valueAs<clu::ast::Module>();
  const auto& routine =
      *static_cast<const clu::ast::Routine*>(module->routines[0]);
  const auto& outer =
      *static_cast<const clu::ast::VarInitStmt*>(routine.statements[0]);
  const auto* const add = static_cast<const clu::ast::BinaryExpr*>(outer.value);
  REQUIRE(add->type == &cursiv::kAstTypeTag<clu::ast::BinaryExpr>);
  CHECK(add->op == clu::ast::BinOp::add);
  const auto* const rhs = static_cast<const clu::ast::BinaryExpr*>(add->right);
  REQUIRE(rhs->type == &cursiv::kAstTypeTag<clu::ast::BinaryExpr>);
  CHECK(rhs->op == clu::ast::BinOp::power);
  const auto* const rhsRight =
      static_cast<const clu::ast::BinaryExpr*>(rhs->right);
  REQUIRE(rhsRight->type == &cursiv::kAstTypeTag<clu::ast::BinaryExpr>);
  CHECK(rhsRight->op == clu::ast::BinOp::power);
}

// An equate's bare name (`Q = foo`) is an expression: `constant: expression |
// type_spec` lists it first, and the reference compiler reads every right side
// but a type set with `p_expr` (PCLU, cmpclu/pdefn1.clu, `p_equate`). Whether
// `foo` names a constant or a type is left to name resolution; a type keyword
// still opens a type_spec (`R = int`).
void check_equate_bare_name_reading() {
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      *language.language.parser,
      "p = proc ()\n    Q = foo\n    R = int\nend p\n");

  const auto* const module = r.valueAs<clu::ast::Module>();
  const auto& routine =
      *static_cast<const clu::ast::Routine*>(module->routines[0]);
  REQUIRE(routine.bodyEquates.size() == 2);

  const auto& bare = *routine.bodyEquates[0];
  REQUIRE(std::holds_alternative<clu::ast::Expression*>(bare.value));
  const auto* const name = static_cast<const clu::ast::NameRef*>(
      std::get<clu::ast::Expression*>(bare.value));
  REQUIRE(name->type == &cursiv::kAstTypeTag<clu::ast::NameRef>);
  CHECK(name->name == "foo");

  CHECK(std::holds_alternative<clu::ast::TypeSpec*>(
      routine.bodyEquates[1]->value));
}

void check_native_shapes() {
  namespace ast = clu::ast;
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();
  const std::string source = R"clu(
_P = PROC [T: TYPE] (a: ARRAY[T], s: SEQUENCE[INT]);
  kind: TYPE;
  c: CHAR := '\101';
  text: STRING := "a\n\"b";
  r: REAL := .5E+2;
  f: ANY := FORCE[INT];
  ping();
  WHILE TRUE DO CONTINUE; END;
  ping() EXCEPT WHEN oops (why: STRING): RETURN; END;
END _p;
)clu";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* module = result.valueAs<ast::Module>();
  const auto* routine =
      module ? cursiv::ast_cast<ast::Routine>(module->routines[0]) : nullptr;

  REQUIRE(routine);
  REQUIRE(routine->parms.size() == 1);
  REQUIRE(routine->parms[0]->isTypeParam);
  REQUIRE(routine->args.size() == 2);
  REQUIRE(routine->statements.size() == 8);
  const auto* array =
      cursiv::ast_cast<ast::ArrayTypeSpec>(routine->args[0]->type);
  const auto* seq =
      cursiv::ast_cast<ast::SequenceTypeSpec>(routine->args[1]->type);
  REQUIRE(array);
  REQUIRE(array->element);
  REQUIRE(seq);
  REQUIRE(seq->element);
  bool ch = false, str = false, real = false, force = false, zero_call = false,
       continued = false, handler = false;
  for (const auto* node : result.nodes()) {
    if (const auto* v = cursiv::ast_cast<ast::CharLit>(node))
      ch |= v->value == "A";
    if (const auto* v = cursiv::ast_cast<ast::StringLit>(node))
      str |= v->value == "a\n\"b";
    if (const auto* v = cursiv::ast_cast<ast::RealLit>(node))
      real |= v->value == 50.;
    if (const auto* v = cursiv::ast_cast<ast::ForceExpr>(node))
      force |= v->type != nullptr;
    if (const auto* v = cursiv::ast_cast<ast::Call>(node))
      zero_call |= v->args.empty();
    continued |= cursiv::ast_cast<ast::ContinueStmt>(node) != nullptr;
    if (const auto* v = cursiv::ast_cast<ast::WhenHandler>(node))
      handler |= v->decls.size() == 1 && v->decls[0]->names.size() == 1 &&
                 v->decls[0]->names[0] == "why";
  }
  REQUIRE(ch);
  REQUIRE(str);
  REQUIRE(real);
  REQUIRE(force);
  REQUIRE(zero_call);
  REQUIRE(continued);
  REQUIRE(handler);
  const auto validation =
      cursiv::test::validationHelper(language.language, source);
  CHECK(validation.diagnostics.empty());
  const std::string set_source =
      "S = {t | t has equal: proctype(t, t) returns(bool)}; "
      "p = proc [u: type]() where u in S; end p;";
  const auto set_result =
      cursiv::test::expectCleanParse(*language.language.parser, set_source);
  const auto* set_module = set_result.valueAs<ast::Module>();
  const auto* set_routine =
      set_module ? cursiv::ast_cast<ast::Routine>(set_module->routines[0])
                 : nullptr;
  const auto* set =
      set_module && set_module->equates.size() == 1
          ? std::get_if<ast::TypeSet*>(&set_module->equates[0]->value)
          : nullptr;

  REQUIRE(set);
  REQUIRE(*set);
  CHECK((*set)->name == "t");
  REQUIRE((*set)->items.size() == 1);
  CHECK((*set)->items[0]->name == "t");
  REQUIRE((*set)->items[0]->ops.size() == 1);
  REQUIRE(set_routine);
  REQUIRE(set_routine->where.size() == 1);
  CHECK(set_routine->where[0]->inName == "S");
  for (const char* invalid :
       {"p = proc t: type() end p", "p = proc(a: array) end p",
        "p = proc(a: sequence int) end p",
        "p = proc() x: any := force int end p",
        "p = proc() x: char := 'ab' end p",
        "p = proc() x: string := \"a\\q\" end p",
        "p = proc() int: int end p"}) {
    const auto bad =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}

// A file holds several modules with equates between them, and a lone `;` is
// an empty body.
void check_modules() {
  namespace ast = clu::ast;
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "n = 1\np = proc () end p;\nm = n;\nc = cluster is q\n"
      "  q = proc () tagcase x others: ; end end q\nend c\n"
      "r = iter () ; end r\n");
  const auto* module = result.valueAs<ast::Module>();
  REQUIRE(module && module->routines.size() == 3);
  REQUIRE(module->equates.size() == 2);
  CHECK(module->equates[1]->name == "m");
  const auto* cluster = cursiv::ast_cast<ast::Cluster>(module->routines[1]);
  REQUIRE(cluster && cluster->routines.size() == 1);
  REQUIRE(cluster->routines[0]->statements.size() == 1);
  const auto* tagcase =
      cursiv::ast_cast<ast::TagcaseStmt>(cluster->routines[0]->statements[0]);
  REQUIRE(tagcase && tagcase->hasOthers && tagcase->othersBody);
  CHECK(tagcase->othersBody->statements.empty());
  const auto* last = cursiv::ast_cast<ast::Routine>(module->routines[2]);
  CHECK(last && last->isIterator && last->name == "r");
}

// A `(` after a primary, `return` or the name of a signal always opens their
// list, on the next line too. No statement starts with a `(`.
void check_calls() {
  namespace ast = clu::ast;
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();
  const std::string source =
      "p = proc ()\n x := f(1)(2).b(3)[4]\n y := x\n (5)\n g.h()(6)\n"
      " signal e(7)\n exit o\n (8)\n return\n (9, 10)\nend p\n";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* module = result.valueAs<ast::Module>();
  const auto* routine =
      module ? cursiv::ast_cast<ast::Routine>(module->routines[0]) : nullptr;
  REQUIRE(routine && routine->statements.size() == 6);
  const auto& all = routine->statements;
  const auto* x = cursiv::ast_cast<ast::AssignStmt>(all[0]);
  REQUIRE(x && x->values.size() == 1);
  const auto* index = cursiv::ast_cast<ast::Index>(x->values[0]);
  REQUIRE(index);
  const auto* outer = cursiv::ast_cast<ast::Call>(index->object);
  REQUIRE(outer && outer->args.size() == 1);
  const auto* select = cursiv::ast_cast<ast::Select>(outer->callee);
  REQUIRE(select && select->name == "b");
  const auto* second = cursiv::ast_cast<ast::Call>(select->object);
  REQUIRE(second && cursiv::ast_cast<ast::Call>(second->callee));
  const auto* y = cursiv::ast_cast<ast::AssignStmt>(all[1]);
  REQUIRE(y && y->values.size() == 1);
  const auto* called = cursiv::ast_cast<ast::Call>(y->values[0]);
  CHECK(called && cursiv::ast_cast<ast::NameRef>(called->callee));
  const auto* statement = cursiv::ast_cast<ast::ExprStmt>(all[2]);
  REQUIRE(statement);
  const auto* invocation = cursiv::ast_cast<ast::Call>(statement->call);
  REQUIRE(invocation && invocation->args.size() == 1);
  const auto* inner = cursiv::ast_cast<ast::Call>(invocation->callee);
  CHECK(inner && inner->args.empty());
  const auto* signal = cursiv::ast_cast<ast::SignalStmt>(all[3]);
  const auto* exit = cursiv::ast_cast<ast::ExitStmt>(all[4]);
  const auto* back = cursiv::ast_cast<ast::ReturnStmt>(all[5]);
  CHECK(signal && signal->values.size() == 1);
  CHECK(exit && exit->values.size() == 1);
  CHECK(back && back->values.size() == 2);
  for (const char* invalid : {"p = proc () x := f (a).b := 2 end p",
                              "p = proc () x: int := f(1) (a).b := 2 end p",
                              "p = proc () return (a).b := 2 end p",
                              "p = proc () a = f (x).b := 2 end p",
                              "p = proc () a = f[1] (x).b := 2 end p",
                              "p = proc () signal e (a)(b) end p"}) {
    const auto bad =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
  const auto typed = cursiv::test::expectCleanParse(
      *language.language.parser, "p = proc () g:int:=gcd() end p\n");
  const auto* other = typed.valueAs<ast::Module>();
  const auto* body =
      other ? cursiv::ast_cast<ast::Routine>(other->routines[0]) : nullptr;
  REQUIRE(body && body->statements.size() == 1);
  const auto* init = cursiv::ast_cast<ast::VarInitStmt>(body->statements[0]);
  REQUIRE(init);
  CHECK(init->name == "g" && init->type);
  CHECK(cursiv::ast_cast<ast::Call>(init->value));
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<clu::CluCoreServices, clu::CluSharedCoreServices,
                             clu::install_core_module>();

  clu_converter_cases::run(*language.language.parser);
  clu_representation_cases::run(*language.language.parser);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".clu")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const auto* const root = result.valueAs<clu::ast::Module>();
      CHECK(root != nullptr);
    }
  }

  REQUIRE(total != 0);

  check_fields(CURSIV_EXAMPLE_DIR);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  check_power_right_assoc();
  check_equate_bare_name_reading();
  check_native_shapes();
  check_calls();
  check_modules();
  return cursiv::test::report("clu_grammar_test");
}
