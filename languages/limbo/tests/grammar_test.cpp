// The grammar's smoke test: the upstream sample and this port's own
// features document both parse clean, and a few real field values read
// back -- a converter that silently gave the wrong value would still pass
// a structural-only check.

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "limbo/CoreServices.hpp"
#include "limbo/ast.hpp"

namespace {

namespace ast = limbo::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<limbo::LimboCoreServices,
                                               limbo::LimboSharedCoreServices,
                                               limbo::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;

  // example1.b: the upstream corpus's own sample.
  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);
    CHECK(program->name == "Command");
    REQUIRE(program->decls.size() == 5);
    const auto* init = as<ast::FunctionDef>(program->decls[4]);
    REQUIRE(init != nullptr);
    REQUIRE(init->nameParts.size() == 1);
    CHECK(init->nameParts[0] == "init");
    REQUIRE(init->signature != nullptr);
    REQUIRE(init->signature->params.size() == 2);
    const auto* ref = as<ast::RefType>(init->signature->params[0]->type);
    const auto* named = ref ? as<ast::NamedType>(ref->target) : nullptr;
    REQUIRE(named != nullptr);
    CHECK(named->id1 == "Draw");
    CHECK(named->id2 == "Context");
  }

  for (const char* path :
       {CURSIV_EXAMPLE_DIR "/calc.b", CURSIV_EXAMPLE_DIR "/diff.b"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }

  // features.b: this port's own document, one of each remaining construct.
  {
    const std::string text = cursiv::test::readFile(CURSIV_TEST_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);
    CHECK(program->name == "Features");

    const auto* mod = as<ast::ModuleDecl>(program->decls[1]);
    REQUIRE(mod != nullptr);
    CHECK(mod->name == "Math");
    REQUIRE(mod->members.size() == 2);
    const auto* con = as<ast::ConDecl>(mod->members[0]);
    REQUIRE(con != nullptr);
    REQUIRE(con->names.size() == 1);
    CHECK(con->names[0] == "PI");

    const auto* adt = as<ast::AdtDecl>(program->decls[2]);
    REQUIRE(adt != nullptr);
    CHECK(adt->name == "Shape");
    REQUIRE(adt->members.size() == 4);
    const auto* selfFn = as<ast::AdtField>(adt->members[2]);
    const auto* fnType =
        selfFn != nullptr ? as<ast::FnType>(selfFn->type) : nullptr;
    REQUIRE(fnType != nullptr);
    REQUIRE(fnType->signature->params.size() == 1);
    REQUIRE(fnType->signature->params[0]->isSelf);
    REQUIRE(fnType->signature->params[0]->refopt);
    const auto* pick = as<ast::PickDecl>(adt->members[3]);
    REQUIRE(pick != nullptr);
    REQUIRE(pick->arms.size() == 2);
    REQUIRE(pick->arms[0]->tags.size() == 2);
    CHECK(pick->arms[0]->tags[1] == "Square");

    const auto* mainFn = as<ast::FunctionDef>(program->decls.back());
    REQUIRE(mainFn != nullptr);
    CHECK(mainFn->nameParts[0] == "main");

    bool foundCast = false, foundCase = false, foundCons = false,
         foundSlice = false;
    for (const ast::Item* item : mainFn->body) {
      const auto* stmt = as<ast::ExprStmt>(item);
      const auto* decl =
          stmt != nullptr ? as<ast::DeclareExpr>(stmt->value) : nullptr;
      const auto* target =
          decl != nullptr ? as<ast::Ident>(decl->target) : nullptr;
      if (target != nullptr && target->name == "n") {
        const auto* cast = as<ast::CastExpr>(decl->value);
        const auto* prim =
            cast != nullptr ? as<ast::PrimType>(cast->type) : nullptr;
        if (prim != nullptr && prim->keyword == "big" &&
            as<ast::IntLit>(cast->operand) != nullptr)
          foundCast = true;
      }
      if (target != nullptr && target->name == "s") {
        const auto* cons = as<ast::BinaryExpr>(decl->value);
        if (cons != nullptr && cons->op == "::") foundCons = true;
      }
      if (target != nullptr && target->name == "p") {
        const auto* idx = as<ast::IndexExpr>(decl->value);
        if (idx != nullptr && idx->isSlice && idx->high != nullptr)
          foundSlice = true;
      }
      if (const auto* c = as<ast::CaseStmt>(item); c != nullptr) {
        if (c->arms.size() == 3 && c->arms[1]->labels[0]->b != nullptr)
          foundCase = true;
      }
    }
    REQUIRE(foundCast);
    REQUIRE(foundCase);
    REQUIRE(foundCons);
    CHECK(foundSlice);
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "f(){ m->obj.fnName(1).value; m->a->b[0]; m->(g(1)); }");
    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program && program->decls.size() == 1);
    const auto* f = as<ast::FunctionDef>(program->decls[0]);
    REQUIRE(f && f->body.size() == 3);
    const auto expr = [&](std::size_t i) {
      const auto* statement = as<ast::ExprStmt>(f->body[i]);
      return statement ? statement->value : nullptr;
    };
    const auto* field = as<ast::MemberExpr>(expr(0));
    REQUIRE(field && field->field == "value");
    const auto* call = as<ast::CallExpr>(field->object);
    REQUIRE(call && call->args.size() == 1);
    const auto* access = as<ast::ModAccessExpr>(call->callee);
    CHECK(access && as<ast::MemberExpr>(access->member));
    const auto* index = as<ast::IndexExpr>(expr(1));
    REQUIRE(index);
    const auto* outer = as<ast::ModAccessExpr>(index->array);
    CHECK(outer && as<ast::ModAccessExpr>(outer->module_));
    const auto* grouped = as<ast::ModAccessExpr>(expr(2));
    CHECK(grouped && as<ast::ParenExpr>(grouped->member));
  }

  // The language manual's table (Section 8.3): `::` sits between `|` and
  // `&&`/`||`, and is right-associative.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        parser, "implement P;\ninit()\n{\n  x := a | b :: c || d;\n}\n");

    const auto* program = as<ast::Program>(result.value);
    const auto* init = program != nullptr
                           ? as<ast::FunctionDef>(program->decls.back())
                           : nullptr;
    const auto* stmt = init != nullptr && !init->body.empty()
                           ? as<ast::ExprStmt>(init->body[0])
                           : nullptr;
    const auto* decl =
        stmt != nullptr ? as<ast::DeclareExpr>(stmt->value) : nullptr;
    const auto* orExpr =
        decl != nullptr ? as<ast::BinaryExpr>(decl->value) : nullptr;
    REQUIRE(orExpr != nullptr);
    CHECK(orExpr->op == "||");
    const auto* consExpr = as<ast::BinaryExpr>(orExpr->left);
    REQUIRE(consExpr != nullptr);
    CHECK(consExpr->op == "::");
    CHECK(as<ast::BinaryExpr>(consExpr->left) != nullptr);
  }
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        parser, "implement P;\ninit()\n{\n  x := a :: b :: c;\n}\n");

    const auto* program = as<ast::Program>(result.value);
    const auto* init = program != nullptr
                           ? as<ast::FunctionDef>(program->decls.back())
                           : nullptr;
    const auto* stmt = init != nullptr && !init->body.empty()
                           ? as<ast::ExprStmt>(init->body[0])
                           : nullptr;
    const auto* decl =
        stmt != nullptr ? as<ast::DeclareExpr>(stmt->value) : nullptr;
    const auto* cons =
        decl != nullptr ? as<ast::BinaryExpr>(decl->value) : nullptr;
    REQUIRE(cons != nullptr);
    CHECK(cons->op == "::");
    REQUIRE(as<ast::BinaryExpr>(cons->left) == nullptr);
    CHECK(as<ast::BinaryExpr>(cons->right) != nullptr);
  }

  {
    const auto result = cursiv::test::expectCleanParse(parser, R"LIMBO(
Thing: adt[T] { value: T; pick { Some => more: T; None => } }
    for { T => copy: fn(nil: self T): T; };
Oops: exception(string);
Alias: type M[T]->Inner[U].Node;
F: type fn[T](x: T): T for { T => copy: fn(nil: self T): T; } raises(Oops);
f[T](x: T): T raises(Oops) {
  { raise Oops("bad"); } exception e { * => return x; }
}
(a, (b, c)) := f[int](1);
init() {
  s := "quoted\" value";
  raw := `raw
value`;
  ch := '\n';
  r := 16RFF;
  realnum := .5e-2;
  based := 16rA.F;
  queue := chan[2] of int;
  queue <- 1;
  queue <-= 2;
  power := 2**3**2;
  power **= 2;
  values := array[] of {1, 2,};
  indexed := array[] of {1 to 3 or 5 => 10, * => 0};
  sequence := list of {1, 2,};
  slice := values[:2];
  other := values[:];
  call := f[int, array of byte](1);
  ops: import (moduleValue);
  first, second: while(1) { break second; }
  spawn (f[int](1));
}
)LIMBO");
    const auto* root = result.valueAs<ast::Program>();
    bool generic = false, constraints = false, raises = false, handler = false;
    bool character = false, based = false, real = false, channel = false,
         send = false;
    bool power = false, slice = false, exports = false, spawn = false,
         labels = false, initializerKeys = false;
    for (const auto* node : result.nodes()) {
      if (const auto* x = as<ast::AdtDecl>(node)) {
        generic |= x->parameters && x->parameters->names.size() == 1;
        constraints |=
            x->constraints.size() == 1 && x->constraints[0]->fields.size() == 1;
      }
      if (const auto* x = as<ast::FunctionDef>(node))
        raises |= x->raises && !x->typeParameters.empty();
      if (const auto* x = as<ast::TryStmt>(node))
        handler |= x->body && x->variable == "e" && x->handlers.size() == 1;
      if (const auto* x = as<ast::IntLit>(node)) {
        character |= x->text == "'\\n'";
        based |= x->text == "16RFF";
      }
      if (const auto* x = as<ast::RealLit>(node)) real |= x->text == ".5e-2";
      if (const auto* x = as<ast::ChanOfExpr>(node))
        channel |= x->size && x->elemType;
      if (const auto* x = as<ast::SendExpr>(node))
        send |= !x->equals && x->target && x->value;
      if (const auto* x = as<ast::BinaryExpr>(node))
        power |= x->op == "**" && as<ast::BinaryExpr>(x->right);
      if (const auto* x = as<ast::IndexExpr>(node))
        slice |= x->isSlice && !x->index;
      if (const auto* x = as<ast::ExportSequence>(node))
        exports |= x->values.size() == 2;
      if (const auto* x = as<ast::SpawnStmt>(node))
        spawn |= x->expression != nullptr;
      if (const auto* x = as<ast::InitElem>(node))
        initializerKeys |= x->keys.size() == 2 && x->keys[0]->b != nullptr;
      if (const auto* x = as<ast::WhileStmt>(node))
        labels |= x->label == "first" && x->additionalLabels.size() == 1;
    }

    REQUIRE(root);
    CHECK(root->name.empty());
    REQUIRE(generic);
    REQUIRE(constraints);
    REQUIRE(raises);
    REQUIRE(handler);
    REQUIRE(character);
    REQUIRE(based);
    REQUIRE(real);
    REQUIRE(channel);
    REQUIRE(send);
    REQUIRE(power);
    REQUIRE(slice);
    REQUIRE(exports);
    REQUIRE(spawn);
    REQUIRE(labels);
    REQUIRE(initializerKeys);
    std::unordered_set<const cursiv::AstNode*> reached;
    bool owned = true;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!reached.insert(&node).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](auto, auto, auto& child) {
            owned &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *root);
    REQUIRE(owned);
    REQUIRE(!root->parent);
    CHECK(reached.size() == result.nodes().size());
  }
  for (const auto source :
       {"implement A,B; x: int;", "_name: int;", "λ: int;", "R5: int;"}) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
  for (const auto source : {"implement if; x:int;", "init(){s:=\"a\nb\";}",
                            "init(){x:=\"bad\\q\";}", "a,b := f();"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto source :
       {"init(){x:=1r0;}", "init(){x:=2r2;}", "init(){x:=37rZ;}",
        "init(){a:=array[] of int;}", "f(*,x:int){}", "M:module{x:int=1;};"}) {
    const auto validated =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!validated.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("limbo_grammar_test");
}
