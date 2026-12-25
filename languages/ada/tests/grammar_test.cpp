// The smoke test of the language: every document under example/ parses
// clean -- no repair, no diagnostics -- and builds a Compilation root.

#include <filesystem>
#include <string>
#include <string_view>

#include "ada/CoreServices.hpp"
#include "ada/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace fs = std::filesystem;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

// The one statement of a `procedure P is begin ... end P;` document, or null
// if the shape does not match.
const ada::ast::Stmt* only_stmt(const cursiv::ParseResult& result) {
  const auto* compilation = as<ada::ast::Compilation>(result.value);
  if (compilation == nullptr || compilation->units.size() != 1) return nullptr;
  const auto* body = as<ada::ast::SubprogramBody>(compilation->units[0]->body);
  if (body == nullptr || body->body == nullptr || body->body->body.size() != 1)
    return nullptr;
  return body->body->body[0];
}

// The value expression of that statement, an assignment, or null.
const ada::ast::Expr* assigned_value(const cursiv::ParseResult& result) {
  const auto* assign = as<ada::ast::AssignStmt>(only_stmt(result));
  return assign == nullptr ? nullptr : assign->value;
}

// The `for` specification of that statement, a loop, or null.
const ada::ast::ForSpec* loop_spec(const cursiv::ParseResult& result) {
  const auto* loop = as<ada::ast::LoopStmt>(only_stmt(result));
  return loop == nullptr ? nullptr : loop->forSpec;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ada::AdaCoreServices, ada::AdaSharedCoreServices,
                             ada::install_core_module>();

  for (const char* source : {"procedure P is begin case True is when True ! "
                             "False => null; end case; end P;",
                             "procedure P is begin X := 1.0E-1; X := "
                             "16#1.F#E-1; X := 1E+1; end P;"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const char* source : {"procedure P is begin X := 1E-1; end P;",
                             "procedure P is begin X := 16#1#E-1; end P;"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  // RM 2.1/2.2: separator spaces and format effectors are Unicode-aware;
  // every format effector other than HT ends a comment.
  for (const char* ending :
       {"\v", "\f", "\xc2\x85", "\xe2\x80\xa8", "\xe2\x80\xa9"}) {
    const std::string source =
        std::string("procedure\xc2\xa0P is begin -- comment") + ending +
        "null; end P;";
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);

    CHECK(as<ada::ast::NullStmt>(only_stmt(result)));
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "package Payload is "
        "type Ref is access all Integer; "
        "type R is abstract tagged null record; "
        "type Hidden (<>) is abstract tagged limited private; "
        "procedure P(X : not null Ref); "
        "function F return not null Ref; "
        "type Callback is access function return not null Ref; "
        "generic Ptr : not null Ref; type Money is delta <> digits <>; "
        "type Plain is delta <>; "
        "type Sync is synchronized new Root with private; "
        "with package AllArgs is new G(others => <>); "
        "package Gen is end Gen; end Payload;");

    bool all = false, abstractRecord = false, privateType = false;
    bool unknown = false, parameter = false, returnType = false;
    bool callback = false, formalObject = false, decimal = false;
    bool ordinary = false, synchronized = false, others = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = as<ada::ast::AccessDef>(node)) {
        all |= value->all_ && value->mark == "Integer";
        callback |= value->isFunction && value->returnNullExclusion;
      }
      if (const auto* value = as<ada::ast::RecordTypeDef>(node))
        abstractRecord |= value->abstract_ && value->tagged_;
      if (const auto* value = as<ada::ast::PrivateTypeDef>(node))
        privateType |= value->abstract_ && value->tagged_ && value->limited_;
      if (const auto* value = as<ada::ast::TypeDecl>(node))
        unknown |= value->name == "Hidden" && value->unknownDiscriminants;
      if (const auto* value = as<ada::ast::Param>(node))
        parameter |= value->names.size() == 1 && value->names[0] == "X" &&
                     value->nullExclusion;
      if (const auto* value = as<ada::ast::SubprogramSpec>(node))
        returnType |= value->name == "F" && value->returnNullExclusion;
      if (const auto* value = as<ada::ast::ObjectDecl>(node))
        formalObject |= value->names.size() == 1 && value->names[0] == "Ptr" &&
                        value->nullExclusion;
      if (const auto* value = as<ada::ast::FormalTypeDef>(node)) {
        decimal |= value->kind == "delta" && value->decimalFixed;
        ordinary |= value->kind == "delta" && !value->decimalFixed;
      }
      if (const auto* value = as<ada::ast::FormalDerivedDef>(node))
        synchronized |= value->synchronized_;
      if (const auto* value = as<ada::ast::GenericFormalPackage>(node))
        others |= value->isBox && value->othersBox;
    }
    REQUIRE(all);
    REQUIRE(abstractRecord);
    REQUIRE(privateType);
    REQUIRE(unknown);
    REQUIRE(parameter);
    REQUIRE(returnType);
    REQUIRE(callback);
    REQUIRE(formalObject);
    REQUIRE(decimal);
    REQUIRE(ordinary);
    REQUIRE(synchronized);
    CHECK(others);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "procedure Payload is "
        "task T is entry E; end T; "
        "task body T is begin accept E do null; end E; end T; "
        "type Pair is record A, B : Integer; end record; "
        "protected type Obj is entry E; procedure M; "
        "function Make return Pair; end Obj; "
        "protected body Obj is entry E when True is begin null; end E; "
        "procedure M is null; function Make return Pair is (A => 1, B => 2); "
        "end Obj; "
        "begin X := (for all I in reverse 1 .. 2 => I > 0); "
        "X := (for some I of reverse Container => True); "
        "L: declare begin null; end L; <<Done>> end Payload;");

    bool inReverse = false, ofReverse = false, block = false, accept = false;
    bool entry = false, task = false, protectedSpec = false,
         protectedBody = false;
    bool endLabel = false, nullProcedure = false, expressionFunction = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = as<ada::ast::QuantifiedExpr>(node)) {
        inReverse |= value->var && value->var->reverse_ && !value->var->isOf;
        ofReverse |= value->var && value->var->reverse_ && value->var->isOf;
      }
      if (const auto* value = as<ada::ast::BlockStmt>(node))
        block |= value->endName == "L";
      if (const auto* value = as<ada::ast::AcceptStmt>(node))
        accept |= value->endName == "E";
      if (const auto* value = as<ada::ast::EntryBody>(node))
        entry |= value->endName == "E";
      if (const auto* value = as<ada::ast::TaskSpec>(node))
        task |= value->endName == "T";
      if (const auto* value = as<ada::ast::ProtectedSpec>(node))
        protectedSpec |= value->endName == "Obj";
      if (const auto* value = as<ada::ast::ProtectedBody>(node))
        protectedBody |= value->endName == "Obj";
      if (const auto* value = as<ada::ast::LabeledStmt>(node))
        endLabel |= value->labels.size() == 1 && value->labels[0] == "Done" &&
                    value->inner == nullptr;
      if (const auto* value = as<ada::ast::SubprogramDecl>(node)) {
        nullProcedure |= value->isNullProc;
        expressionFunction |=
            as<ada::ast::Aggregate>(value->exprBody) != nullptr;
      }
    }
    REQUIRE(inReverse);
    REQUIRE(ofReverse);
    REQUIRE(block);
    REQUIRE(accept);
    REQUIRE(entry);
    REQUIRE(task);
    REQUIRE(protectedSpec);
    REQUIRE(protectedBody);
    REQUIRE(endLabel);
    REQUIRE(nullProcedure);
    CHECK(expressionFunction);
  }

  int checked = 0;

  // hello.ada, pkg1_body.ada and the semtest_* files live beside this test,
  // not in the corpus.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ada")
        continue;
      ++checked;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<ada::ast::Compilation>();
      CHECK(root != nullptr);
    }
  }

  REQUIRE(checked != 0);

  // Aspects and overriding indicators stay attached to each declaration.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "package Café is "
        "procedure P with Pre => X > 0, Post => X > 1; "
        "overriding procedure A; not overriding procedure B; "
        "not overriding procedure R renames X; "
        "not overriding procedure S is separate; "
        "not overriding procedure I is new G; "
        "task T is not overriding entry E; end T; end Café;");

    bool aspects = false, positive = false, negative = false;
    bool rename = false, stub = false, instance = false, entry = false;
    for (const auto* node : result.nodes()) {
      if (const auto* decl = as<ada::ast::SubprogramDecl>(node)) {
        if (decl->aspects.size() == 2 && decl->aspects[0]->name == "Pre" &&
            decl->aspects[1]->name == "Post" && decl->aspects[0]->value &&
            decl->aspects[1]->value)
          aspects = true;
      }
      if (const auto* spec = as<ada::ast::SubprogramSpec>(node)) {
        positive |=
            spec->name == "A" && spec->overriding_ && !spec->notOverriding;
        negative |=
            spec->name == "B" && spec->overriding_ && spec->notOverriding;
        rename |= spec->name == "R" && spec->notOverriding;
        stub |= spec->name == "S" && spec->notOverriding;
      }
      if (const auto* decl = as<ada::ast::GenericInstantiation>(node))
        instance |= decl->name == "I" && decl->notOverriding;
      if (const auto* decl = as<ada::ast::EntryDecl>(node))
        entry |= decl->name == "E" && decl->notOverriding;
    }
    REQUIRE(aspects);
    REQUIRE(positive);
    REQUIRE(negative);
    REQUIRE(rename);
    REQUIRE(stub);
    REQUIRE(instance);
    CHECK(entry);
  }

  // RM 4.4: `and`/`or`/`xor` never mix without parentheses.
  {
    const std::string chain =
        "procedure P is A, B, C, R : Boolean; begin R := A and B and C; "
        "end P;";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, chain);
    const auto* outer = as<ada::ast::BinaryExpr>(assigned_value(result));

    REQUIRE(outer != nullptr);
    CHECK(outer->op == ada::ast::Operator::and_);
    const auto* inner = as<ada::ast::BinaryExpr>(outer->left);
    REQUIRE(inner != nullptr);
    CHECK(inner->op == ada::ast::Operator::and_);

    const std::string mixed =
        "procedure P is A, B, C, R : Boolean; begin R := A and B or C; "
        "end P;";
    cursiv::test::expectCleanParse(*language.language.parser, mixed);
    const auto mixedValidation =
        cursiv::test::validationHelper(language.language, mixed);

    REQUIRE(mixedValidation.diagnostics.size() == 1);

    const std::string parenMixed =
        "procedure P is A, B, C, R : Boolean; begin R := (A and B) or C; "
        "end P;";
    cursiv::test::expectCleanParse(*language.language.parser, parenMixed);

    CHECK(cursiv::test::validationHelper(language.language, parenMixed)
              .diagnostics.empty());
    const auto rightGrouped = cursiv::test::validationHelper(
        language.language, "procedure P is begin R := A and (B or C); end P;");
    CHECK(rightGrouped.diagnostics.empty());
  }

  // RM 4.3.1(7), 4.3.3(3): one positional component is a parenthesized
  // expression; a bare name is an expression in a choice, a subtype in a
  // loop, where `A'Range` is a range (RM 4.1.4) and `F (X)` an iterator.
  {
    const auto parse = [&](std::string_view text) {
      cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (result.cst().recovered() || !result.diagnostics.empty())
        result.value = nullptr;
      return result;
    };

    const auto qualified = parse("procedure P is begin S := T'(42); end P;");
    const auto* q = as<ada::ast::QualifiedExpr>(assigned_value(qualified));
    REQUIRE(q != nullptr);
    REQUIRE(as<ada::ast::NumericLit>(q->value) != nullptr);

    const auto paren = parse("procedure P is begin S := (42); end P;");
    const auto* grouped = as<ada::ast::GroupedExpr>(assigned_value(paren));
    REQUIRE(grouped != nullptr);
    REQUIRE(as<ada::ast::NumericLit>(grouped->value) != nullptr);

    const auto record =
        parse("procedure P is begin R := (X => 10, Y => 20); end P;");
    const auto* agg = as<ada::ast::Aggregate>(assigned_value(record));
    REQUIRE(agg != nullptr);
    REQUIRE(agg->items.size() == 2);
    REQUIRE(agg->items[0]->tests.size() == 1);
    REQUIRE(as<ada::ast::Ident>(agg->items[0]->tests[0]) != nullptr);

    const auto choice = parse(
        "procedure P is begin case C is when Red => null; "
        "when others => null; end case; end P;");
    const auto* cs = as<ada::ast::CaseStmt>(only_stmt(choice));
    REQUIRE(cs != nullptr);
    REQUIRE(cs->alts.size() == 2);
    REQUIRE(cs->alts[0]->choices.size() == 1);
    REQUIRE(as<ada::ast::Ident>(cs->alts[0]->choices[0]) != nullptr);

    const auto subtype = parse(
        "procedure P is begin for I in Integer loop null; end loop; end P;");
    const auto* sub = loop_spec(subtype);
    REQUIRE(sub != nullptr);
    REQUIRE(!sub->isIterator);
    REQUIRE(as<ada::ast::SubtypeIndication>(sub->range) != nullptr);

    const auto range = parse(
        "procedure P is begin for I in A'Range loop null; end loop; end P;");
    const auto* rs = loop_spec(range);
    REQUIRE(rs != nullptr);
    REQUIRE(!rs->isIterator);
    REQUIRE(as<ada::ast::AttrExpr>(rs->range) != nullptr);

    const auto iterator = parse(
        "procedure P is begin for E in Iterate (C) loop null; end loop; end "
        "P;");
    const auto* it = loop_spec(iterator);
    REQUIRE(it != nullptr);
    REQUIRE(it->isIterator);
    REQUIRE(as<ada::ast::CallExpr>(it->range) != nullptr);

    const auto of_loop =
        parse("procedure P is begin for E of C loop null; end loop; end P;");
    const auto* of = loop_spec(of_loop);
    REQUIRE(of != nullptr);
    REQUIRE(of->isOf);
    REQUIRE(of->isIterator);
    CHECK(as<ada::ast::Ident>(of->range) != nullptr);
  }

  // RM 3.8, 6.1, 6.4: a variant part follows the components of a record, if
  // any; the arguments of a call belong to its name; a string names an
  // operator only with a suffix.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "procedure P is "
        "type R is record A : T; B : T; case A is when 1 => C : T; "
        "when 2 => case B is when 3 => null; end case; end case; end record; "
        "type S is record case A is when 1 => null; end case; end record; "
        "begin Q; \"+\" (\"a\", X => B (1)).all; end P;");
    const auto* unit = as<ada::ast::Compilation>(result.value);
    REQUIRE(unit != nullptr && unit->units.size() == 1);
    const auto* body = as<ada::ast::SubprogramBody>(unit->units[0]->body);
    REQUIRE(body != nullptr && body->decls.size() == 2);

    const auto* r = as<ada::ast::TypeDecl>(body->decls[0]);
    const auto* def = r ? as<ada::ast::RecordTypeDef>(r->def) : nullptr;
    REQUIRE(def != nullptr && def->variant != nullptr);
    CHECK(def->components.size() == 2);
    REQUIRE(def->variant->variants.size() == 2);
    CHECK(def->variant->variants[0]->components.size() == 1);
    CHECK(def->variant->variants[0]->nested == nullptr);
    CHECK(def->variant->variants[1]->components.empty());
    CHECK(def->variant->variants[1]->nested != nullptr);
    const auto* s = as<ada::ast::TypeDecl>(body->decls[1]);
    const auto* alone = s ? as<ada::ast::RecordTypeDef>(s->def) : nullptr;
    CHECK(alone != nullptr && alone->components.empty() && alone->variant);

    REQUIRE(body->body != nullptr && body->body->body.size() == 2);
    const auto* bare = as<ada::ast::ProcCallStmt>(body->body->body[0]);
    CHECK(bare != nullptr && as<ada::ast::Ident>(bare->target) != nullptr);
    const auto* call = as<ada::ast::ProcCallStmt>(body->body->body[1]);
    const auto* all = call ? as<ada::ast::AllExpr>(call->target) : nullptr;
    const auto* plus = all ? as<ada::ast::CallExpr>(all->prefix) : nullptr;
    REQUIRE(plus != nullptr && plus->args.size() == 2);
    const auto* name = as<ada::ast::Ident>(plus->callee);
    CHECK(name != nullptr && name->text == "\"+\"");
    CHECK(as<ada::ast::StringLit>(plus->args[0]->value) != nullptr);
    CHECK(as<ada::ast::CallExpr>(plus->args[1]->value) != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ada_grammar_test");
}
