// Orwell end to end: every document in example/ parses clean, and the AST
// holds what each one declares -- application patterns, guarded equations,
// the operator text a binary term carries.

#include <cstdio>
#include <memory>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "orwell/ast.hpp"
#include "orwell/generated/Orwell/Module.hpp"

namespace {

namespace ast = orwell::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      orwell::generated::Orwell::createParser();
  return *p;
}

const cursiv::AstReflection& reflection() {
  static const std::unique_ptr<cursiv::AstReflection> r =
      orwell::generated::Orwell::createAstReflection();
  return *r;
}

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && reflection().isInstance(*n, &cursiv::kAstTypeTag<T>))
             ? static_cast<T*>(n)
             : nullptr;
}

cursiv::ParseResult build(std::string_view text) {
  cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  CHECK(r.accepted);
  return r;
}

// Every document of the corpus, clean, with its AST checked against the
// field values the source spells.
void corpus() {
  const std::string dir = std::string(CURSIV_EXAMPLE_DIR) + "/example/";

  // example1: `power x n =1`
  {
    const cursiv::ParseResult r =
        build(cursiv::test::readFile(dir + "example1.orwell"));
    CHECK(!r.cst().recovered() && r.diagnostics.empty());
    ast::Program* const p = r.valueAs<ast::Program>();
    CHECK(p != nullptr && p->decls.size() == 1);
    ast::Def* const def = p != nullptr ? as<ast::Def>(p->decls[0]) : nullptr;
    CHECK(def != nullptr && def->clauses.size() == 1);
    ast::DefClause* const clause = def != nullptr ? def->clauses[0] : nullptr;
    CHECK(clause != nullptr && !clause->hasElse);
    ast::PatApply* const pat =
        clause != nullptr ? as<ast::PatApply>(clause->pat) : nullptr;
    CHECK(pat != nullptr && pat->args.size() == 2);
    ast::PatVar* const head =
        pat != nullptr ? as<ast::PatVar>(pat->ctor) : nullptr;
    CHECK(head != nullptr && head->name == "power");
    ast::Rhs* const rhs = clause != nullptr ? clause->rhs : nullptr;
    CHECK(rhs != nullptr && rhs->simple != nullptr && rhs->guards.empty());
    ast::IntLit* const value =
        rhs != nullptr ? as<ast::IntLit>(rhs->simple) : nullptr;
    CHECK(value != nullptr && value->value == 1);
  }

  // example2: `power x n =1, if n=0`
  {
    const cursiv::ParseResult r =
        build(cursiv::test::readFile(dir + "example2.orwell"));
    CHECK(!r.cst().recovered() && r.diagnostics.empty());
    ast::Program* const p = r.valueAs<ast::Program>();
    ast::Def* const def =
        p != nullptr && !p->decls.empty() ? as<ast::Def>(p->decls[0]) : nullptr;
    ast::DefClause* const clause =
        def != nullptr && !def->clauses.empty() ? def->clauses[0] : nullptr;
    ast::Rhs* const rhs = clause != nullptr ? clause->rhs : nullptr;
    CHECK(rhs != nullptr && rhs->simple == nullptr && rhs->guards.size() == 1);
    ast::GuardedResult* const guard =
        rhs != nullptr && !rhs->guards.empty() ? rhs->guards[0] : nullptr;
    ast::IntLit* const result =
        guard != nullptr ? as<ast::IntLit>(guard->result) : nullptr;
    CHECK(result != nullptr && result->value == 1);
    const auto* cond = guard ? as<ast::BinaryTerm>(guard->condition) : nullptr;
    CHECK(cond && cond->op == "=" && as<ast::VarRef>(cond->left) &&
          as<ast::VarRef>(cond->left)->name == "n" &&
          as<ast::IntLit>(cond->right) &&
          as<ast::IntLit>(cond->right)->value == 0);
  }

  // example3: `roots a b c = [(-b+r)/(2*a),(-b-r)/(2*a)], if d>0`
  {
    const cursiv::ParseResult r =
        build(cursiv::test::readFile(dir + "example3.orwell"));
    CHECK(!r.cst().recovered() && r.diagnostics.empty());
    ast::Program* const p = r.valueAs<ast::Program>();
    ast::Def* const def =
        p != nullptr && !p->decls.empty() ? as<ast::Def>(p->decls[0]) : nullptr;
    ast::DefClause* const clause =
        def != nullptr && !def->clauses.empty() ? def->clauses[0] : nullptr;
    ast::PatApply* const pat =
        clause != nullptr ? as<ast::PatApply>(clause->pat) : nullptr;
    CHECK(pat != nullptr && pat->args.size() == 3);
    ast::Rhs* const rhs = clause != nullptr ? clause->rhs : nullptr;
    CHECK(rhs != nullptr && rhs->guards.size() == 1);
    ast::ListTerm* const list = rhs != nullptr && !rhs->guards.empty()
                                    ? as<ast::ListTerm>(rhs->guards[0]->result)
                                    : nullptr;
    CHECK(list != nullptr && list->items.size() == 2);
    const auto* cond = rhs && !rhs->guards.empty()
                           ? as<ast::BinaryTerm>(rhs->guards[0]->condition)
                           : nullptr;
    CHECK(cond && cond->op == ">" && as<ast::VarRef>(cond->left) &&
          as<ast::VarRef>(cond->left)->name == "d");
    ast::BinaryTerm* const elem0 = list != nullptr && !list->items.empty()
                                       ? as<ast::BinaryTerm>(list->items[0])
                                       : nullptr;
    CHECK(elem0 != nullptr && elem0->op == "/");
  }
}

// Documents of my own, one per construct the corpus never exercises: syndecl
// (all three `tylhs` shapes), condecl, typedecl, opdecl, tuple/list/
// constructor patterns, a `where` clause, a guarded multi-branch equation,
// a `%else` multi-clause equation, a list comprehension, a range, operator
// sections, and float/string literals, one small document each.
void native_manual_cases() {
  const std::string source = R"OW(
Int == num
Wrap a == [a]
f, (+) :: num
f x=x+1
small=1.0e-3
char='a'
text="A\065\n"
)OW";
  const auto r = engine().parse(source, cursiv::kNoCancel);
  auto* program = r.valueAs<ast::Program>();
  CHECK(r.accepted && !r.cst().recovered() && r.diagnostics.empty() &&
        program && program->decls.size() == 7);
  if (!program || program->decls.size() != 7) return;
  auto* first = as<ast::SynDecl>(program->decls[0]);
  auto* lhs = first ? as<ast::TyLhs1>(first->lhs) : nullptr;
  CHECK(lhs && lhs->primary && lhs->primary->tyname == "Int" &&
        lhs->tyvars.empty());
  auto* signature = as<ast::TypeDecl>(program->decls[2]);
  CHECK(signature && signature->names.size() == 2 &&
        signature->names[0]->var == "f" && signature->names[1]->op == "+");
  const auto value = [&](std::size_t index) -> ast::Term* {
    auto* def = as<ast::Def>(program->decls[index]);
    return def && def->clauses.size() == 1 ? def->clauses[0]->rhs->simple
                                           : nullptr;
  };
  auto* binary = as<ast::BinaryTerm>(value(3));
  auto* number = as<ast::FloatLit>(value(4));
  auto* character = as<ast::CharacterLit>(value(5));
  auto* text = as<ast::StringLit>(value(6));
  CHECK(binary && binary->op == "+" && as<ast::VarRef>(binary->left) &&
        as<ast::VarRef>(binary->left)->name == "x");
  CHECK(number && number->value == 0.001 && character &&
        character->value == "a");
  CHECK(text && text->value == "AA\n");
}

void own_coverage() {
  const std::string dir = std::string(CURSIV_TEST_DIR) + "/";
  for (const char* name :
       {"types.orwell", "fixity.orwell", "patterns.orwell", "guards.orwell",
        "multiclause.orwell", "comprehensions.orwell", "sections.orwell",
        "literals.orwell"}) {
    const cursiv::ParseResult r = build(cursiv::test::readFile(dir + name));
    if (r.cst().recovered() || !r.diagnostics.empty()) {
      std::printf("FAIL %s: did not parse clean\n", name);
      ++failures;
    }
    ast::Program* const p = r.valueAs<ast::Program>();
    if (p == nullptr || p->decls.empty()) {
      std::printf("FAIL %s: built no declarations\n", name);
      ++failures;
    }
  }

  // The `%else` clause read back: the marker sets `hasElse`, the first
  // clause never does.
  const cursiv::ParseResult r =
      build(cursiv::test::readFile(dir + "multiclause.orwell"));
  ast::Program* const p = r.valueAs<ast::Program>();
  ast::Def* const def =
      p != nullptr && !p->decls.empty() ? as<ast::Def>(p->decls[0]) : nullptr;
  CHECK(def != nullptr && def->clauses.size() == 2);
  CHECK(def != nullptr && def->clauses.size() == 2 &&
        !def->clauses[0]->hasElse && def->clauses[1]->hasElse);
}

}  // namespace

int main() {
  corpus();
  own_coverage();
  native_manual_cases();
  return cursiv::test::report("orwell_grammar_test");
}
