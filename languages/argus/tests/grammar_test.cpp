// The smoke test of the language: every document under tests/ and the example
// parse clean, and one of them is read back for real field values.

#include <iterator>
#include <string>
#include <string_view>
#include <variant>

#include "argus/CoreServices.hpp"
#include "argus/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<argus::ArgusCoreServices,
                                               argus::ArgusSharedCoreServices,
                                               argus::install_core_module>();

  // An escape ends at its own letter: the closing quote after `\n` closes.
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, R"arg(
E = equates
  Line = "\n" || "\^M\!a\&@"
  Ctl = '\^G'
end E
)arg");
    const auto* m = cursiv::ast_cast<argus::ast::Module>(r.value);
    const auto* eq =
        m ? cursiv::ast_cast<argus::ast::Equates_>(m->unit) : nullptr;
    REQUIRE(eq != nullptr && eq->equates.size() == 2);
    const auto* line =
        std::get_if<argus::ast::Expression*>(&eq->equates[0]->value);
    const auto* concat =
        line ? cursiv::ast_cast<argus::ast::BinaryExpr>(*line) : nullptr;
    REQUIRE(concat != nullptr && concat->op == argus::ast::Operator::concat);
    const auto* left = cursiv::ast_cast<argus::ast::StringLit>(concat->left);
    const auto* right = cursiv::ast_cast<argus::ast::StringLit>(concat->right);
    CHECK(left != nullptr && left->value == R"("\n")");
    CHECK(right != nullptr && right->value == R"("\^M\!a\&@")");
  }

  // MIT Argus Reference Manual (1987), sections 6.2 and 9.16: exponent
  // association and lexical forms missing from the former narrow terminals.
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, R"arg(
E = equates
  Power = 2 ** 3 ** 4
  A = .0314E+2
  B = 3.
  C = 314e-2
  D = '\''
  S = "quoted \" text"
  Octal = \177
  Hex = \#FF
end E
)arg");

    const auto* m = cursiv::ast_cast<argus::ast::Module>(r.value);
    const auto* eq =
        m ? cursiv::ast_cast<argus::ast::Equates_>(m->unit) : nullptr;
    REQUIRE(eq != nullptr);
    REQUIRE(eq->equates.size() == 8);
    const auto* powerExpr =
        std::get_if<argus::ast::Expression*>(&eq->equates[0]->value);
    const auto* power =
        powerExpr ? cursiv::ast_cast<argus::ast::BinaryExpr>(*powerExpr)
                  : nullptr;
    REQUIRE(power != nullptr);
    CHECK(power->op == argus::ast::Operator::power);
    REQUIRE(cursiv::ast_cast<argus::ast::BinaryExpr>(power->right) != nullptr);
    REQUIRE(cursiv::ast_cast<argus::ast::BinaryExpr>(power->left) == nullptr);
    for (std::size_t i = 1; i <= 3; ++i) {
      const auto* value =
          std::get_if<argus::ast::Expression*>(&eq->equates[i]->value);
      REQUIRE(value != nullptr);
      CHECK(cursiv::ast_cast<argus::ast::RealLit>(*value) != nullptr);
    }
    for (std::size_t i = 6; i <= 7; ++i) {
      const auto* value =
          std::get_if<argus::ast::Expression*>(&eq->equates[i]->value);
      REQUIRE(value != nullptr);
      CHECK(cursiv::ast_cast<argus::ast::IntLit>(*value) != nullptr);
    }
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "_Identity = PROC (_value: INT) RETURNS(INT) "
        "RETURN _value END _Identity");

    const auto bindings = cursiv::test::expectCleanParse(
        *language.language.parser,
        "P = proc(xs: sequence[int with {copy: copier}]) end P");

    bool foundBinding = false;
    for (const auto* node : bindings.nodes()) {
      if (const auto* actual = cursiv::ast_cast<argus::ast::TypeActual>(node)) {
        if (actual->bindings.size() == 1 &&
            actual->bindings[0]->names.size() == 1 &&
            actual->bindings[0]->names[0] == "copy")
          foundBinding = true;
      }
    }
    CHECK(foundBinding);
  }

  // Appendix I groups parameters, exception payloads and returned values
  // with explicit delimiters; preserve their individual members.
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, R"arg(
Allowed = {t | t has copy: proctype(t) returns(t)}
P = proc [t: type](xs: atomic array[int], f: proctype())
    returns(int, int) signals(oops(int, string))
  own counter: int := 0
  a: atomic record[x: int]
  b: atomic variant[x: int]
  x: int := f()[1]
  c: proctype(int) := bind f(1)
  tagcase value
    tag a (x: int): return(1, 2)
  end
  tagtest value
    wtag a (x: int): signal oops(1, "text")
  end
  tagwait value
    tag a (x: int): yield(1, 2)
  end
  f() except
    when oops(x: int, y: string): exit done(1, 2)
    others(e: string): return(0, 0)
  end
  return(1, 2)
end P
)arg");

    bool own = false, index = false, bind = false, formals = false,
         signals = false, returned = false, signalled = false, yielded = false,
         exited = false, tag = false, atomicTag = false, handled = false,
         others = false, typeSet = false;
    for (const auto* node : r.nodes()) {
      if (const auto* body = cursiv::ast_cast<argus::ast::Body>(node))
        own |= body->ownVars.size() == 1;
      index |= cursiv::ast_cast<argus::ast::IndexExpr>(node) != nullptr;
      if (const auto* closure = cursiv::ast_cast<argus::ast::BindExpr>(node))
        bind |=
            closure->args.size() == 1 &&
            cursiv::ast_cast<argus::ast::Reference>(closure->target) != nullptr;
      if (const auto* p = cursiv::ast_cast<argus::ast::Procedure>(node)) {
        formals |= p->parms.size() == 1;
        signals |= p->signals && p->signals->exceptions.size() == 1 &&
                   p->signals->exceptions[0]->types.size() == 2;
      }
      if (const auto* s = cursiv::ast_cast<argus::ast::ReturnStatement>(node))
        returned |= s->values.size() == 2;
      if (const auto* s = cursiv::ast_cast<argus::ast::SignalStatement>(node))
        signalled |= s->values.size() == 2;
      if (const auto* s = cursiv::ast_cast<argus::ast::YieldStatement>(node))
        yielded |= s->values.size() == 2;
      if (const auto* s = cursiv::ast_cast<argus::ast::ExitStatement>(node))
        exited |= s->values.size() == 2;
      if (const auto* t = cursiv::ast_cast<argus::ast::TagArm>(node))
        tag |= t->declName == "x" && t->declType;
      if (const auto* t = cursiv::ast_cast<argus::ast::ATagArm>(node))
        atomicTag |= t->decls.size() == 1;
      if (const auto* h = cursiv::ast_cast<argus::ast::WhenHandler>(node))
        handled |= h->decls.size() == 2;
      if (const auto* h = cursiv::ast_cast<argus::ast::OthersHandler>(node))
        others |= h->decls.size() == 1;
      if (const auto* set = cursiv::ast_cast<argus::ast::TypeSet>(node))
        typeSet |= set->binder == "t" && set->elements.size() == 1;
    }
    REQUIRE(own);
    REQUIRE(index);
    REQUIRE(bind);
    REQUIRE(formals);
    REQUIRE(signals);
    REQUIRE(returned);
    REQUIRE(signalled);
    REQUIRE(yielded);
    REQUIRE(exited);
    REQUIRE(tag);
    REQUIRE(atomicTag);
    REQUIRE(handled);
    REQUIRE(others);
    CHECK(typeSet);
  }

  const char* const docs[] = {
      CURSIV_TEST_DIR "/statements.arg",       //
      CURSIV_TEST_DIR "/expressions.arg",      //
      CURSIV_TEST_DIR "/types.arg",            //
      CURSIV_TEST_DIR "/guardian.arg",         //
      CURSIV_TEST_DIR "/cluster.arg",          //
      CURSIV_TEST_DIR "/iterator.arg",         //
      CURSIV_TEST_DIR "/equates_generic.arg",  //
      CURSIV_EXAMPLE_DIR "/mailer.arg",
  };

  // The texts must outlive every read of the parsed trees below: every
  // string_view in a CST/AST points into them.
  std::string texts[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i)
    texts[i] = cursiv::test::readFile(docs[i]);

  for (std::size_t i = 0; i < std::size(docs); ++i) {
    REQUIRE(!texts[i].empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, texts[i]);

    const auto* const root = result.valueAs<argus::ast::Module>();
    CHECK(root != nullptr);
  }

  // Read real field values back out of statements.arg: a converter that
  // silently yields the wrong value would still pass every structural check
  // above.
  const cursiv::ParseResult result =
      language.language.parser->parse(texts[0], cursiv::kNoCancel);
  const auto& module = *static_cast<const argus::ast::Module*>(result.value);
  REQUIRE(module.unit != nullptr);
  REQUIRE(module.unit->type == &cursiv::kAstTypeTag<argus::ast::Procedure>);

  const auto& demo = *static_cast<const argus::ast::Procedure*>(module.unit);
  CHECK(demo.name == "Demo");
  CHECK(demo.endName == "Demo");
  REQUIRE(demo.args.size() == 1);
  REQUIRE(demo.args[0]->names.size() == 2);
  CHECK(demo.args[0]->names[0] == "a");
  CHECK(demo.args[0]->names[1] == "b");
  REQUIRE(demo.returns != nullptr);
  REQUIRE(demo.returns->types.size() == 1);
  REQUIRE(demo.signals != nullptr);
  REQUIRE(demo.signals->exceptions.size() == 1);
  CHECK(demo.signals->exceptions[0]->name == "oops");

  // The first statement is `x: int` -- a declaration with no initializer.
  REQUIRE(demo.body != nullptr);
  REQUIRE(!demo.body->statements.empty());
  REQUIRE(demo.body->statements[0]->type ==
          &cursiv::kAstTypeTag<argus::ast::DeclStatement>);
  const auto& firstDecl =
      *static_cast<const argus::ast::DeclStatement*>(demo.body->statements[0]);
  REQUIRE(firstDecl.decls.size() == 1);
  REQUIRE(firstDecl.decls[0]->names.size() == 1);
  CHECK(firstDecl.decls[0]->names[0] == "x");
  CHECK(firstDecl.initExprs.empty());

  // Precedence: `||` shares a level with `+`/`-`, `cand` with `&`, `cor`
  // with `|` (Argus Reference Manual §9.16, Table 9-2) -- not tiers of
  // their own. expressions.arg's E42-E47 probe every mixed pair; each
  // must fold left to right, the second operator applied last (at the
  // root) over the first (nested on the left).
  {
    const cursiv::ParseResult exprResult =
        language.language.parser->parse(texts[1], cursiv::kNoCancel);
    const auto& exprModule =
        *static_cast<const argus::ast::Module*>(exprResult.value);
    const auto* const equates =
        cursiv::ast_cast<argus::ast::Equates_>(exprModule.unit);
    REQUIRE(equates != nullptr);

    auto find = [&](std::string_view name) -> const argus::ast::Expression* {
      for (const argus::ast::Equate* const e : equates->equates) {
        if (e == nullptr || e->name != name) continue;
        const auto* const expr =
            std::get_if<argus::ast::Expression*>(&e->value);
        return expr != nullptr ? *expr : nullptr;
      }
      return nullptr;
    };
    auto foldsLeft = [&](std::string_view name, argus::ast::Operator rootOp) {
      const auto* const top =
          cursiv::ast_cast<argus::ast::BinaryExpr>(find(name));
      return top != nullptr && top->op == rootOp &&
             cursiv::ast_cast<argus::ast::BinaryExpr>(top->left) != nullptr;
    };
    REQUIRE(foldsLeft("E42", argus::ast::Operator::concat));
    REQUIRE(foldsLeft("E43", argus::ast::Operator::add));
    REQUIRE(foldsLeft("E44", argus::ast::Operator::cand));
    REQUIRE(foldsLeft("E45", argus::ast::Operator::and_));
    REQUIRE(foldsLeft("E46", argus::ast::Operator::cor));
    CHECK(foldsLeft("E47", argus::ast::Operator::or_));
  }

  // `x := 5` assigns a variable; `x[1] := 5` and `x.a := 5` store an element.
  {
    auto first_stmt_type =
        [&](const std::string& src) -> const cursiv::AstTypeTag* {
      const std::string text =
          "P = proc ()\n  x: int\n  " + src + "\n  end P\n";
      const cursiv::ParseResult r =
          cursiv::test::expectCleanParse(*language.language.parser, text, src);
      const auto* const m = r.valueAs<argus::ast::Module>();
      if (m == nullptr) return nullptr;
      const auto* const proc = cursiv::ast_cast<argus::ast::Procedure>(m->unit);
      if (proc == nullptr || proc->body == nullptr ||
          proc->body->statements.size() < 2)
        return nullptr;
      return proc->body->statements[1]->type;
    };
    REQUIRE(first_stmt_type("x := 5") ==
            &cursiv::kAstTypeTag<argus::ast::AssignStatement>);
    for (const auto* const store : {"x[1] := 5", "x.a := 5", "self.a := 5"})
      CHECK(first_stmt_type(store) ==
            &cursiv::kAstTypeTag<argus::ast::IndexAssignStatement>);

    // A type name, `self` and the result of a call are no variables, and the
    // words that open a definition are no values.
    for (const auto* const body :
         {"int := 5", "self := 5", "f(1) := 5", "x i := 5", "x = creator"}) {
      const std::string text = "P = proc() " + std::string(body) + " end P";
      const auto refused =
          language.language.parser->parse(text, cursiv::kNoCancel);
      CHECK(refused.cst().recovered() || !refused.diagnostics.empty());
    }
  }

  {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser,
                                       "Bank = guardian is open "
                                       "start = handler() end start "
                                       "make = creator() end make "
                                       "get = proc() end get "
                                       "open = creator() end open "
                                       "stop = handler() end stop end Bank");
    const auto* guardian = cursiv::ast_cast<argus::ast::Guardian>(
        parsed.valueAs<argus::ast::Module>()->unit);
    REQUIRE(guardian);
    REQUIRE(guardian->opsBefore.size() == 3);
    REQUIRE(guardian->creator);
    REQUIRE(guardian->opsAfter.size() == 1);
    CHECK(guardian->opsBefore[0]->name == "start");
    CHECK(guardian->opsBefore[1]->name == "make");
    CHECK(guardian->opsBefore[2]->name == "get");
    CHECK(guardian->creator->name == "open");
    CHECK(guardian->opsAfter[0]->name == "stop");
  }

  // A statement ends where the next name starts, and `T$g(2)` calls `T$g`.
  {
    const cursiv::ParseResult calls = cursiv::test::expectCleanParse(
        *language.language.parser,
        "P = proc() f(1) x := T$g(2) a.b[3] := T$h[int](4) end P");
    const auto* const module = calls.valueAs<argus::ast::Module>();
    const auto* const proc =
        cursiv::ast_cast<argus::ast::Procedure>(module->unit);
    REQUIRE(proc != nullptr && proc->body->statements.size() == 3);
    CHECK(
        cursiv::ast_cast<argus::ast::CallStatement>(proc->body->statements[0]));

    const auto* const assign = cursiv::ast_cast<argus::ast::AssignStatement>(
        proc->body->statements[1]);
    REQUIRE(assign != nullptr);
    const auto* const call =
        cursiv::ast_cast<argus::ast::Call>(assign->valueCall);
    REQUIRE(call != nullptr && call->args.size() == 1);
    const auto* const g =
        cursiv::ast_cast<argus::ast::DollarExpr>(call->callee);
    CHECK(g != nullptr && g->name == "g" && g->actualParms.empty());

    const auto* const store =
        cursiv::ast_cast<argus::ast::IndexAssignStatement>(
            proc->body->statements[2]);
    REQUIRE(store != nullptr);
    const auto* const element =
        cursiv::ast_cast<argus::ast::IndexExpr>(store->target);
    REQUIRE(element != nullptr);
    CHECK(cursiv::ast_cast<argus::ast::Selection>(element->target));
    const auto* const value = cursiv::ast_cast<argus::ast::Call>(store->value);
    REQUIRE(value != nullptr);
    const auto* const h =
        cursiv::ast_cast<argus::ast::DollarExpr>(value->callee);
    CHECK(h != nullptr && h->name == "h" && h->actualParms.size() == 1);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("argus_grammar_test");
}
