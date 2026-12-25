// The grammar end to end: every document under example/ (the upstream
// corpus) and tests/ (constructs the corpus never reaches) parses clean
// (recovered() false, no diagnostics, the right root type), and a few real
// field values come back out of two documents' ASTs.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "action/ast.hpp"
#include "action/generated/Action/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      action::generated::Action::createParser();
  return *p;
}

void the_examples_parse() {
  std::vector<fs::path> docs;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".act")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path primes_doc;
  fs::path hello_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), text, doc.filename().string());

    const auto* const root = result.valueAs<action::ast::File>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "primes.act") primes_doc = doc;
    if (doc.filename() == "example1.act") hello_doc = doc;
  }
  REQUIRE(!primes_doc.empty());
  REQUIRE(!hello_doc.empty());

  // Read a few real field values out of primes.act: a converter or a
  // structural mistake would still leave `recovered()` false and the root
  // type right, so only reading the fields back catches it.
  {
    const std::string text = cursiv::test::readFile(primes_doc.string());
    const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
    const auto& file = *static_cast<const action::ast::File*>(result.value);
    REQUIRE(file.modules.size() == 1);
    const action::ast::ProgModule& module = *file.modules[0];
    REQUIRE(!module.decls.empty());
    REQUIRE(module.decls[0]->type ==
            &cursiv::kAstTypeTag<action::ast::DefineDecl>);
    const auto& define =
        *static_cast<const action::ast::DefineDecl*>(module.decls[0]);
    REQUIRE(define.defs.size() == 3);
    CHECK(define.defs[0]->name == "size");
    CHECK(define.defs[0]->value == "8190");
    REQUIRE(module.routines.size() == 1);
    REQUIRE(module.routines[0]->type ==
            &cursiv::kAstTypeTag<action::ast::ProcRoutine>);
    const auto& proc =
        *static_cast<const action::ast::ProcRoutine*>(module.routines[0]);
    CHECK(proc.name == "Primes");
    CHECK(!proc.body.empty());
  }

  // ...and from example1.act, that a routine call and its string argument
  // survive.
  {
    const std::string text = cursiv::test::readFile(hello_doc.string());
    const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
    const auto& file = *static_cast<const action::ast::File*>(result.value);
    const action::ast::ProgModule& module = *file.modules[0];
    const auto& proc =
        *static_cast<const action::ast::ProcRoutine*>(module.routines[0]);
    CHECK(proc.name == "hello");
    REQUIRE(proc.body.size() == 2);
    REQUIRE(proc.body[0]->type ==
            &cursiv::kAstTypeTag<action::ast::RoutineCallStmt>);
    const auto& call =
        *static_cast<const action::ast::RoutineCallStmt*>(proc.body[0]);
    CHECK(call.name == "PrintE");
    REQUIRE(call.args.size() == 1);
    REQUIRE(call.args[0]->type ==
            &cursiv::kAstTypeTag<action::ast::StrLiteral>);
    const auto& arg =
        *static_cast<const action::ast::StrLiteral*>(call.args[0]);
    CHECK(arg.text == "Hello World");
  }

  // Precedence and associativity, checked at AST level:
  // unary minus tighter than `*`, `*` tighter than `+`, XOR/`!` a bitwise
  // arithmetic operator (not relational), a bare condition read as truthy
  // beside a comparison, and AND/OR chained left to right at equal
  // precedence.
  {
    const auto parse_proc = [](const std::string& stmt) {
      static std::vector<std::unique_ptr<std::string>> kept;
      kept.push_back(std::make_unique<std::string>(
          "PROC T()\n   BYTE a, b, c, d\n   " + stmt + "\nRETURN\n"));
      return cursiv::test::expectCleanParse(engine(), *kept.back(), stmt);
    };
    const auto first_stmt =
        [](const cursiv::ParseResult& result) -> const action::ast::Stmt* {
      if (result.value == nullptr) return nullptr;
      const auto& file = *static_cast<const action::ast::File*>(result.value);
      const auto& proc = *static_cast<const action::ast::ProcRoutine*>(
          file.modules[0]->routines[0]);
      return proc.body.empty() ? nullptr : proc.body[0];
    };
    const auto as_assign_value =
        [&](const std::string& expr) -> const action::ast::Expr* {
      static std::vector<cursiv::ParseResult> results;
      results.push_back(parse_proc("a = " + expr));
      const auto* const stmt = first_stmt(results.back());
      if (stmt == nullptr ||
          stmt->type != &cursiv::kAstTypeTag<action::ast::AssignStmt>)
        return nullptr;
      return static_cast<const action::ast::AssignStmt*>(stmt)->value;
    };
    const auto is_binary =
        [](const action::ast::Expr* e,
           action::ast::ArithOp op) -> const action::ast::BinaryExpr* {
      if (e == nullptr ||
          e->type != &cursiv::kAstTypeTag<action::ast::BinaryExpr>)
        return nullptr;
      const auto* const b = static_cast<const action::ast::BinaryExpr*>(e);
      return b->op == op ? b : nullptr;
    };

    // ACTION! reference manual IV.3.2 and IV.4.1.2: apostrophe-prefixed
    // character constants and arithmetic bitwise operators are native.
    {
      const auto* character =
          cursiv::ast_cast<action::ast::NumberLiteral>(as_assign_value("'v"));
      REQUIRE(character);
      CHECK(character->text == "'v");
      for (const char* text : {"b & c", "b AND c"})
        CHECK(is_binary(as_assign_value(text), action::ast::ArithOp::band));
      for (const char* text : {"b % c", "b OR c"})
        CHECK(is_binary(as_assign_value(text), action::ast::ArithOp::bor));
      const auto* outer =
          is_binary(as_assign_value("b % c & d"), action::ast::ArithOp::bor);
      REQUIRE(outer);
      REQUIRE(is_binary(outer->right, action::ast::ArithOp::band));
      const auto quoted = parse_proc("PrintE(\"a \"\"quoted\"\" string\")");
      const auto* call =
          cursiv::ast_cast<action::ast::RoutineCallStmt>(first_stmt(quoted));
      const auto* value =
          call && call->args.size() == 1
              ? cursiv::ast_cast<action::ast::StrLiteral>(call->args[0])
              : nullptr;
      REQUIRE(value);
      CHECK(value->text == "a \"quoted\" string");
    }

    // Initial values in `[]`, `SET` before a record, parameters split by
    // commas, `RETURN` inside a statement and a call with two arguments.
    {
      const std::string text =
          "SET 5+p^=cat\n"
          "REC r\n"
          "BYTE h=[0], p_1=$D000\n"
          "BYTE ARRAY a=[1 2]\n"
          "BYTE FUNC f(BYTE x, CARD y)\n"
          "  IF x=g(1,2) AND (y=0 OR x=1) THEN RETURN(x) FI\n"
          "RETURN(0)\n";
      const auto parsed = cursiv::test::expectCleanParse(engine(), text, "new");
      const auto& file = *parsed.valueAs<action::ast::File>();
      const auto& module = *file.modules[0];
      REQUIRE(module.decls.size() == 4);
      const auto* set =
          cursiv::ast_cast<action::ast::SetDirective>(module.decls[0]);
      CHECK(set && set->address->items.size() == 4 &&
            set->value->items.size() == 1);
      CHECK(cursiv::ast_cast<action::ast::RecordDecl>(module.decls[1]));
      const auto& bytes =
          *static_cast<const action::ast::FundDecl*>(module.decls[2]);
      CHECK(bytes.idents[0]->bracketed && !bytes.idents[1]->bracketed);
      const auto& func =
          *static_cast<const action::ast::FuncRoutine*>(module.routines[0]);
      CHECK(func.params.size() == 2);
      REQUIRE(func.body.size() == 2);
      CHECK(func.body[1]->type ==
            &cursiv::kAstTypeTag<action::ast::ReturnStmt>);
      const auto& branch =
          *static_cast<const action::ast::IfStmt*>(func.body[0]);
      const auto& chain =
          *static_cast<const action::ast::BoolChain*>(branch.cond);
      CHECK(chain.right->type ==
            &cursiv::kAstTypeTag<action::ast::GroupedCond>);
      const auto& compare =
          *static_cast<const action::ast::Compare*>(chain.left);
      const auto* call = cursiv::ast_cast<action::ast::FuncCall>(compare.right);
      CHECK(call && call->args.size() == 2);

      // A directive and an address hold one value, a keyword is never a name
      // and the declarations after a routine need MODULE.
      for (const std::string bad :
           {"SET 1=2 3\nPROC a() RETURN\n", "SET 1 2=3\nPROC a() RETURN\n",
            "BYTE a=2 3\nPROC a() RETURN\n", "BYTE FUNC=5\nPROC a() RETURN\n",
            "PROC a() INT x EXIT r\nPROC b() RETURN\n",
            "PROC a() q y INT x EXIT r\nPROC b() RETURN\n",
            "PROC a() DEFINE x=\"s\" INT y EXIT r\nPROC b() RETURN\n",
            "PROC a() BYTE FUNC f() INT x RETURN r\nPROC b() RETURN\n",
            "PROC a() RETURN\nINT x\nPROC b() RETURN\n",
            "PROC a() RETURN\nSET 1=2\nINT x\nPROC b() RETURN\n"}) {
        const auto refused = engine().parse(bad, cursiv::kNoCancel);
        CHECK(!refused.accepted || refused.cst().recovered());
      }
    }

    // A type opens a declaration, or the next function when FUNC follows it.
    // MODULE alone opens a module, which may be empty.
    {
      const std::string text =
          "BYTE a CARD FUNC f(BYTE n) BYTE b CARD c BYTE FUNC g() RETURN(1) "
          "MODULE MODULE INT d PROC p() INT e RETURN MODULE BYTE h";
      const auto parsed = cursiv::test::expectCleanParse(engine(), text, text);
      const auto& modules = parsed.valueAs<action::ast::File>()->modules;
      REQUIRE(modules.size() == 4);
      REQUIRE(modules[0]->routines.size() == 2);
      const auto* f =
          cursiv::ast_cast<action::ast::FuncRoutine>(modules[0]->routines[0]);
      CHECK(f && f->params.size() == 1 && f->decls.size() == 2 &&
            f->body.empty());
      CHECK(modules[1]->decls.empty() && modules[1]->routines.empty());
      REQUIRE(modules[2]->decls.size() == 1);
      const auto* p =
          cursiv::ast_cast<action::ast::ProcRoutine>(modules[2]->routines[0]);
      CHECK(p && p->decls.size() == 1 && p->body.size() == 1);
      CHECK(modules[3]->decls.size() == 1 && modules[3]->routines.empty());
    }
    // The fields of a record stand in brackets.
    {
      const std::string text =
          "TYPE rec=[BYTE a,b CARD c] BYTE d PROC p() RETURN";
      const auto parsed = cursiv::test::expectCleanParse(engine(), text, text);
      const auto& decls =
          parsed.valueAs<action::ast::File>()->modules[0]->decls;
      REQUIRE(decls.size() == 2);
      const auto* types = cursiv::ast_cast<action::ast::TypeDecl>(decls[0]);
      REQUIRE(types && types->records.size() == 1);
      CHECK(types->records[0]->fields.size() == 2);
      const auto refused = engine().parse("TYPE t=BYTE a", cursiv::kNoCancel);
      CHECK(!refused.accepted || refused.cst().recovered());
    }
    // A directive stands among declarations or among statements.
    {
      const std::string text =
          "SET 1=2 PROC a() INT i SET 1=2 i=1 SET 3=4 i=2 RETURN SET 5=6 "
          "PROC b() RETURN";
      const auto parsed = cursiv::test::expectCleanParse(engine(), text, text);
      const auto& modules = parsed.valueAs<action::ast::File>()->modules;
      REQUIRE(modules.size() == 1);
      CHECK(modules[0]->decls.size() == 1);
      REQUIRE(modules[0]->routines.size() == 2);
      const auto* a =
          cursiv::ast_cast<action::ast::ProcRoutine>(modules[0]->routines[0]);
      REQUIRE(a && a->decls.size() == 2 && a->body.size() == 5);
      CHECK(cursiv::ast_cast<action::ast::SetDirective>(a->decls[1]));
      CHECK(cursiv::ast_cast<action::ast::SetDirective>(a->body[1]));
      CHECK(cursiv::ast_cast<action::ast::SetDirective>(a->body[4]));
    }
    // A name and its parentheses: a call, or an element when one number
    // stands between them, which only an assignment writes to.
    {
      const auto element = parse_proc("a(b(1)) = 2");
      const auto* assign =
          cursiv::ast_cast<action::ast::AssignStmt>(first_stmt(element));
      const auto* target =
          assign ? cursiv::ast_cast<action::ast::ArrRef>(assign->target)
                 : nullptr;
      REQUIRE(target);
      CHECK(target->name == "a" &&
            cursiv::ast_cast<action::ast::ArrRef>(target->index));
      const auto statement = parse_proc("a(b(1, 2))");
      const auto* call =
          cursiv::ast_cast<action::ast::RoutineCallStmt>(first_stmt(statement));
      REQUIRE(call && call->args.size() == 1);
      CHECK(call->name == "a" &&
            cursiv::ast_cast<action::ast::FuncCall>(call->args[0]));
    }

    // `*` binds tighter than `+`: 2 + 3 * 4 is 2 + (3 * 4).
    {
      const auto* const add =
          is_binary(as_assign_value("2 + 3 * 4"), action::ast::ArithOp::add);
      REQUIRE(add != nullptr);
      CHECK(is_binary(add->right, action::ast::ArithOp::mul) != nullptr);
    }
    // Unary minus binds tighter than `*`: -b * c is (-b) * c.
    {
      const auto* const mul =
          is_binary(as_assign_value("-b * c"), action::ast::ArithOp::mul);
      REQUIRE(mul != nullptr);
      CHECK(mul->left->type == &cursiv::kAstTypeTag<action::ast::UnaryMinus>);
    }
    // `!` is bitwise XOR (an arithmetic operator), never "not equal".
    {
      CHECK(is_binary(as_assign_value("b ! c"), action::ast::ArithOp::bxor) !=
            nullptr);
    }
    // A comparison takes the specific (Compare) reading, not the bare-value
    // catch-all (ArithCond) -- and vice versa for a condition with no
    // relational operator at all.
    {
      const cursiv::ParseResult cmp = parse_proc("IF a > 0 THEN\n c = 1\nFI");
      const auto* const if_stmt =
          static_cast<const action::ast::IfStmt*>(first_stmt(cmp));
      REQUIRE(if_stmt != nullptr);
      REQUIRE(if_stmt->cond->type ==
              &cursiv::kAstTypeTag<action::ast::Compare>);

      const cursiv::ParseResult bare = parse_proc("IF a THEN\n c = 1\nFI");
      const auto* const bare_if =
          static_cast<const action::ast::IfStmt*>(first_stmt(bare));
      REQUIRE(bare_if != nullptr);
      CHECK(bare_if->cond->type ==
            &cursiv::kAstTypeTag<action::ast::ArithCond>);
    }
    // AND/OR chain their comparisons left to right, at equal precedence:
    // `a=b OR c=d AND a=c` is `(a=b OR c=d) AND a=c`, not `a=b OR (c=d AND
    // a=c)`.
    {
      const cursiv::ParseResult chain =
          parse_proc("IF a = b OR c = d AND a = c THEN\n c = 1\nFI");
      const auto* const if_stmt =
          static_cast<const action::ast::IfStmt*>(first_stmt(chain));
      REQUIRE(if_stmt != nullptr);
      REQUIRE(if_stmt->cond->type ==
              &cursiv::kAstTypeTag<action::ast::BoolChain>);
      const auto& outer =
          *static_cast<const action::ast::BoolChain*>(if_stmt->cond);
      CHECK(outer.op == action::ast::BoolOp::and_);
      REQUIRE(outer.right->type == &cursiv::kAstTypeTag<action::ast::Compare>);
      CHECK(outer.left->type == &cursiv::kAstTypeTag<action::ast::BoolChain>);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("action_grammar_test");
}
