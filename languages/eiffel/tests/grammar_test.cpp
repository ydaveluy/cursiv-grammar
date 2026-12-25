// The grammar end to end: every document under example/ parses clean
// (recovered() false, no diagnostics, the right root type), and a few real
// field values come back out of one document's AST.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "eiffel/ast.hpp"
#include "eiffel/generated/Eiffel/Module.hpp"
#include "lexical_cases.hpp"

namespace {

namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      eiffel::generated::Eiffel::createParser();
  return *p;
}

void the_examples_parse() {
  const auto reflection = eiffel::generated::Eiffel::createAstReflection();
  eiffel_lexical::run(engine(), *reflection);
  std::vector<fs::path> docs;
  // `features.e` and `inspect.e` live beside this test, not in the corpus:
  // they are written here for the constructs the corpus never reaches.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".e")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path readback_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), text, doc.filename().string());

    const auto* const root = result.valueAs<eiffel::ast::ClassDecl>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "application.e" &&
        doc.parent_path().filename() == "100_doors")
      readback_doc = doc;
  }

  REQUIRE(!readback_doc.empty());

  // Read a few real field values out of one document's AST: a converter or a
  // link that silently misfires would still leave `recovered()` false and
  // the root type right, so only reading the fields back catches it.
  const std::string text = cursiv::test::readFile(readback_doc.string());
  const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
  const auto& cls = *static_cast<const eiffel::ast::ClassDecl*>(result.value);
  CHECK(cls.name == "APPLICATION");
  REQUIRE(cls.creators.size() == 1);
  REQUIRE(cls.creators[0]->procedures.size() == 1);
  CHECK(cls.creators[0]->procedures[0] == "make");
  REQUIRE(!cls.features.empty());
  bool found_initialize = false;
  for (const eiffel::ast::FeatureClause* const clause : cls.features)
    for (const eiffel::ast::FeatureDeclaration* const decl : clause->features)
      for (const eiffel::ast::NewFeatureName* const name : decl->names)
        if (name->name == "initialize_closed_doors") found_initialize = true;
  REQUIRE(found_initialize);

  {
    namespace ast = eiffel::ast;
    const auto native = cursiv::test::expectCleanParse(
        engine(), R"e(class C [G -> BASE rename old_name as new_name end,
                     H -> {FIRST rename a as b end, SECOND rename c as d end}]
feature
  make
    do
      create x.make (1, 2)
      create Result
      from variant remaining: 10 until done loop step variant after_step: 9 end
    end
end)e");
    const auto* type = native.valueAs<ast::ClassDecl>();

    REQUIRE(type);
    REQUIRE(type->generics.size() == 2);
    REQUIRE(type->features.size() == 1);
    const auto* first = type->generics[0];
    const auto* second = type->generics[1];
    REQUIRE(first->constraints.size() == 1);
    REQUIRE(first->constraints[0]->renames.size() == 1);
    CHECK(first->constraints[0]->renames[0]->from == "old_name");
    CHECK(first->constraints[0]->renames[0]->to == "new_name");
    REQUIRE(second->constraints.size() == 2);
    REQUIRE(second->constraints[0]->renames.size() == 1);
    REQUIRE(second->constraints[1]->renames.size() == 1);
    CHECK(second->constraints[0]->renames[0]->to == "b");
    CHECK(second->constraints[1]->renames[0]->to == "d");
    const auto* declaration = type->features[0]->features.size() == 1
                                  ? type->features[0]->features[0]
                                  : nullptr;
    const auto* body =
        declaration && declaration->value && declaration->value->body
            ? declaration->value->body->body
            : nullptr;
    REQUIRE(body);
    REQUIRE(body->items.size() == 3);
    const auto* creation =
        cursiv::ast_cast<ast::CreationInstruction>(body->items[0]);
    const auto* target =
        creation ? cursiv::ast_cast<ast::NameExpr>(creation->target) : nullptr;
    REQUIRE(creation);
    REQUIRE(target);
    CHECK(target->name == "x");
    REQUIRE(!target->called);
    CHECK(creation->member == "make");
    REQUIRE(creation->called);
    REQUIRE(creation->args.size() == 2);
    const auto* result_creation =
        cursiv::ast_cast<ast::CreationInstruction>(body->items[1]);
    REQUIRE(result_creation);
    REQUIRE(cursiv::ast_cast<ast::ResultExpr>(result_creation->target));
    CHECK(result_creation->member.empty());
    const auto* loop = cursiv::ast_cast<ast::LoopInstruction>(body->items[2]);
    REQUIRE(loop);
    CHECK(loop->variantBeforeTag == "remaining");
    CHECK(loop->variantAfterTag == "after_step");
    REQUIRE(loop->variantBefore);
    CHECK(loop->variantAfter);
  }

  {
    const auto native =
        cursiv::test::expectCleanParse(engine(), R"e(class C feature
      text: STRING = "tag[
This contains ]" and a quoted "word".
]tag"
    end)e");
    const auto* type = native.valueAs<eiffel::ast::ClassDecl>();

    REQUIRE(type);
    REQUIRE(type->features.size() == 1);
    REQUIRE(type->features[0]->features.size() == 1);
    CHECK(type->features[0]->features[0]->value->explicitValue == R"e("tag[
This contains ]" and a quoted "word".
]tag")e");
  }
  {
    cursiv::test::expectCleanParse(
        engine(), "class C feature text: STRING = \"prefix[content\" end");
  }

  // A `(` after a name, a `[` or a `-` after an expression go on with it on
  // the next line, but `$` takes the name alone. An instruction is a call or an
  // assignment, and starts with no operator but the `@` of a cursor.
  {
    namespace ast = eiffel::ast;
    const auto native = cursiv::test::expectCleanParse(engine(), R"e(class C
feature
  f
    require
      alone:;
      named: a
      (b).c
      last:
    do
      x := a.b
      (c).d
      x := a
      [c].d
      x := a
      - c
      x := (a)
      (c).d
      x := $a
      (c).d
      from until a loop create a.b
      (c) end
      @a.b
      @a [1] := agent {A}.f (?)
      a ?= b + c
      precursor
      (b).c
    end
end)e");
    const auto* type = native.valueAs<ast::ClassDecl>();
    REQUIRE(type && type->features.size() == 1);
    const auto& features = type->features[0]->features;
    REQUIRE(features.size() == 1 && features[0]->value);
    const auto* routine = features[0]->value->body;
    REQUIRE(routine && routine->precondition && routine->body);
    const auto& clauses = routine->precondition->clauses;
    REQUIRE(clauses.size() == 3);
    CHECK(clauses[0]->tag == "alone" && !clauses[0]->condition);
    const auto* named =
        cursiv::ast_cast<ast::QualifiedCall>(clauses[1]->condition);
    REQUIRE(clauses[1]->tag == "named" && named && named->member == "c");
    const auto* called = cursiv::ast_cast<ast::NameExpr>(named->target);
    CHECK(called && called->called && called->args.size() == 1);
    CHECK(clauses[2]->tag == "last" && !clauses[2]->condition);
    const auto& items = routine->body->items;
    REQUIRE(items.size() == 12);
    const auto value = [&](std::size_t at) -> const ast::Expr* {
      const auto* assignment = cursiv::ast_cast<ast::Assignment>(items[at]);
      return assignment ? assignment->value : nullptr;
    };
    const auto* call = cursiv::ast_cast<ast::QualifiedCall>(value(0));
    REQUIRE(call && call->member == "d");
    const auto* inner = cursiv::ast_cast<ast::QualifiedCall>(call->target);
    CHECK(inner && inner->called && inner->args.size() == 1);
    const auto* index = cursiv::ast_cast<ast::QualifiedCall>(value(1));
    CHECK(index && cursiv::ast_cast<ast::IndexExpr>(index->target));
    const auto* minus = cursiv::ast_cast<ast::BinaryExpr>(value(2));
    CHECK(minus && minus->op == "-");
    CHECK(cursiv::ast_cast<ast::ParenExpr>(value(3)));
    CHECK(cursiv::ast_cast<ast::ExprInstruction>(items[4]));
    const auto* address = cursiv::ast_cast<ast::AddressExpr>(value(5));
    CHECK(address && cursiv::ast_cast<ast::NameExpr>(address->operand));
    CHECK(cursiv::ast_cast<ast::ExprInstruction>(items[6]));
    const auto* loop = cursiv::ast_cast<ast::LoopInstruction>(items[7]);
    REQUIRE(loop && loop->loopBody && loop->loopBody->items.size() == 1);
    const auto* creation =
        cursiv::ast_cast<ast::CreationInstruction>(loop->loopBody->items[0]);
    CHECK(creation && creation->called && creation->args.size() == 1);
    const auto* forth = cursiv::ast_cast<ast::ExprInstruction>(items[8]);
    const auto* cursor =
        forth ? cursiv::ast_cast<ast::UnaryExpr>(forth->value) : nullptr;
    CHECK(cursor && cursor->op == "@" &&
          cursiv::ast_cast<ast::QualifiedCall>(cursor->operand));
    const auto* put = cursiv::ast_cast<ast::Assignment>(items[9]);
    CHECK(put && !put->attempt &&
          cursiv::ast_cast<ast::UnaryExpr>(put->target));
    const auto* agent = cursiv::ast_cast<ast::Agent>(value(9));
    REQUIRE(agent && agent->member == "f" && agent->args.size() == 1);
    const auto* owner = cursiv::ast_cast<ast::ManifestConstant>(agent->target);
    CHECK(owner && owner->type && owner->text.empty());
    const auto* attempt = cursiv::ast_cast<ast::Assignment>(items[10]);
    CHECK(attempt && attempt->attempt &&
          cursiv::ast_cast<ast::BinaryExpr>(attempt->value));
    const auto* parent = cursiv::ast_cast<ast::ExprInstruction>(items[11]);
    const auto* parentCall =
        parent ? cursiv::ast_cast<ast::QualifiedCall>(parent->value) : nullptr;
    REQUIRE(parentCall && parentCall->member == "c");
    const auto* precursor =
        cursiv::ast_cast<ast::PrecursorExpr>(parentCall->target);
    CHECK(precursor && precursor->value && precursor->value->called);
    for (const char* invalid :
         {"class C feature f do x := a (b) := c end end",
          "class C feature f do x := a [b] := c end end",
          "class C feature f do x := $a.b end end",
          "class C feature f do if a then b else c end.d end end",
          "class C feature f require t: u: a do end end",
          "class C feature f do a + b end end",
          "class C feature f do x := i i + 2 end end",
          "class C feature f do a - 1 end end",
          "class C feature f do - 1 end end", "class C feature f do 1 end end",
          "class C feature f do (a) end end",
          "class C feature f do a.b ?= c end end",
          "class C feature f do create {A} a.b\n(d).e end end",
          "class C feature f do precursor (d) := a end end",
          "class C feature f do x := agent a [1] end end",
          "class C feature f do until a loop b end end end"}) {
      const auto bad = engine().parse(invalid, cursiv::kNoCancel);
      CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("eiffel_grammar_test");
}
