// The smoke test of the language: build the container the way a workspace
// does, read every document under example/, and check each tree. One file's
// values are read back too, so a converter that silently yields the wrong
// value cannot pass unnoticed.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "powerbuilder/CoreServices.hpp"
#include "powerbuilder/ast.hpp"

namespace {

bool is_source_export(const std::filesystem::path& p) {
  static const char* const kExts[] = {".sra", ".srf", ".srm", ".srq",
                                      ".srs", ".sru", ".srw"};
  const std::string ext = p.extension().string();
  for (const char* e : kExts)
    if (ext == e) return true;
  return false;
}

template <class T>
const T* as(const cursiv::AstNode* node) {
  return node != nullptr && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}

void the_examples_parse() {
  std::vector<std::filesystem::path> files;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (is_source_export(entry.path())) files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<powerbuilder::PowerbuilderCoreServices,
                             powerbuilder::PowerbuilderSharedCoreServices,
                             powerbuilder::install_core_module>();
  for (const std::string_view number : {"1e999", "1e-999"}) {
    const std::string source = "global function double f (); return " +
                               std::string(number) + " end function";
    const auto result =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!result.diagnostics.empty());
  }

  {
    const std::string source = R"pb(global function double f()
                                    ;
      /* outer /* inner */ outer */
      x=9007199254740993
      x=12345678901234.5678901234
      x=32.
      x="~~" + "next"
      x='~n~t~r~v~f~b~"~'~~~065~h42~o103'
      return
      MessageBox("a","b")
      end function)pb";
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* p = r.valueAs<powerbuilder::ast::Document>();
    const auto* f = p && p->items.size() == 1
                        ? as<powerbuilder::ast::FunctionBody>(p->items[0])
                        : nullptr;

    REQUIRE(f);
    REQUIRE(f->body.size() == 7);
    const char* numbers[] = {"9007199254740993", "12345678901234.5678901234",
                             "32."};
    for (std::size_t i = 0; i < 3; ++i) {
      const auto* a = as<powerbuilder::ast::AssignStmt>(f->body[i]);
      const auto* n = a && a->rhs.size() == 1
                          ? as<powerbuilder::ast::NumberLit>(a->rhs[0])
                          : nullptr;
      REQUIRE(n);
      CHECK(n->value == numbers[i]);
    }
    const auto* a = as<powerbuilder::ast::AssignStmt>(f->body[3]);
    const auto* bin = a && a->rhs.size() == 1
                          ? as<powerbuilder::ast::BinaryExpr>(a->rhs[0])
                          : nullptr;
    const auto* left =
        bin ? as<powerbuilder::ast::StringLit>(bin->left) : nullptr;
    const auto* right =
        bin ? as<powerbuilder::ast::StringLit>(bin->right) : nullptr;
    const auto* escaped = as<powerbuilder::ast::AssignStmt>(f->body[4]);
    const auto* text = escaped && escaped->rhs.size() == 1
                           ? as<powerbuilder::ast::StringLit>(escaped->rhs[0])
                           : nullptr;
    const auto* ret = as<powerbuilder::ast::ReturnStmt>(f->body[5]);
    REQUIRE(left);
    CHECK(left->value == "~");
    REQUIRE(right);
    CHECK(right->value == "next");
    REQUIRE(text);
    CHECK(text->value == "\n\t\r\v\f\b\"'~ABC");
    REQUIRE(ret);
    REQUIRE(!ret->value);
    CHECK(as<powerbuilder::ast::ExprStmt>(f->body[6]));
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "global function string continued(); return \"a&\n b\" end function");
    const auto* p = r.valueAs<powerbuilder::ast::Document>();
    const auto* f = p && p->items.size() == 1
                        ? as<powerbuilder::ast::FunctionBody>(p->items[0])
                        : nullptr;
    const auto* ret = f && f->body.size() == 1
                          ? as<powerbuilder::ast::ReturnStmt>(f->body[0])
                          : nullptr;
    const auto* str =
        ret ? as<powerbuilder::ast::StringLit>(ret->value) : nullptr;

    REQUIRE(str);
    CHECK(str->value == "a b");
    const auto invalid = language.language.parser->parse(
        "global function string f(); return \"a\n b\" end function",
        cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "function long f() library \"native.dll\" alias for \"RealName;ansi\"\n"
        "function long g() throws exception\n"
        "global subroutine run(); call Parent::create fetch cur using "
        "descriptor desc end subroutine");
    const auto* p = r.valueAs<powerbuilder::ast::Document>();
    const auto* f =
        p && p->items.size() == 3
            ? as<powerbuilder::ast::FunctionForwardDecl>(p->items[0])
            : nullptr;
    const auto* g =
        p && p->items.size() == 3
            ? as<powerbuilder::ast::FunctionForwardDecl>(p->items[1])
            : nullptr;
    const auto* run = p && p->items.size() == 3
                          ? as<powerbuilder::ast::FunctionBody>(p->items[2])
                          : nullptr;
    const auto* call = run && run->body.size() == 2
                           ? as<powerbuilder::ast::Call>(run->body[0])
                           : nullptr;
    const auto* fetch = run && run->body.size() == 2
                            ? as<powerbuilder::ast::FetchStmt>(run->body[1])
                            : nullptr;

    REQUIRE(f);
    CHECK(f->libraryName == "native.dll");
    CHECK(f->aliasText == "RealName;ansi");
    REQUIRE(g);
    CHECK(g->throwsName == "exception");
    REQUIRE(call);
    CHECK(call->name == "Parent");
    CHECK(call->ancestorMethod == "create");
    REQUIRE(fetch);
    CHECK(fetch->usingDescriptor);
  }

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const cursiv::AstNode* const root = result.value;
    const powerbuilder::ast::Document* const doc =
        as<powerbuilder::ast::Document>(root);
    REQUIRE(doc != nullptr);
    REQUIRE(!doc->items.empty());

    // Read every field a value converter can silently get wrong: a number,
    // an unescaped string, a case-insensitive keyword spelling.
    if (path.filename() == "example4.sra") {
      REQUIRE(doc->items.size() == 4);

      const powerbuilder::ast::TypeDecl* const type =
          as<powerbuilder::ast::TypeDecl>(doc->items[0]);
      REQUIRE(type != nullptr);
      CHECK(type->name == "main");
      REQUIRE(type->super_ != nullptr);
      CHECK(type->super_->name == "application");

      // `on main.create`: CREATE is also a soft-keyword identifier segment,
      // so the dotted path absorbs it as an ordinary trailing segment rather
      // than leaving it for a separate suffix.
      const powerbuilder::ast::OnBody* const on =
          as<powerbuilder::ast::OnBody>(doc->items[2]);
      REQUIRE(on != nullptr);
      REQUIRE(on->target != nullptr);
      REQUIRE(on->target->segments.size() == 2);
      CHECK(on->target->segments[0]->name == "main");
      CHECK(on->target->segments[1]->name == "create");
      REQUIRE(on->body.size() == 1);

      const powerbuilder::ast::AssignStmt* const assign =
          as<powerbuilder::ast::AssignStmt>(on->body[0]);
      const powerbuilder::ast::Path* const assignTarget =
          assign != nullptr ? as<powerbuilder::ast::Path>(assign->target)
                            : nullptr;
      const powerbuilder::ast::StringLit* const rhs =
          assign != nullptr && assign->rhs.size() == 1
              ? as<powerbuilder::ast::StringLit>(assign->rhs[0])
              : nullptr;
      REQUIRE(assign != nullptr);
      REQUIRE(assignTarget != nullptr);
      REQUIRE(assignTarget->segments.size() == 1);
      CHECK(assignTarget->segments[0]->name == "appname");
      CHECK(assign->op == "=");
      REQUIRE(rhs != nullptr);
      CHECK(rhs->value == "main");

      const powerbuilder::ast::EventBody* const event =
          as<powerbuilder::ast::EventBody>(doc->items[3]);
      REQUIRE(event != nullptr);
      REQUIRE(event->body.size() == 1);

      const powerbuilder::ast::ExprStmt* const exprStmt =
          as<powerbuilder::ast::ExprStmt>(event->body[0]);
      const powerbuilder::ast::Call* const call =
          exprStmt != nullptr ? as<powerbuilder::ast::Call>(exprStmt->value)
                              : nullptr;
      REQUIRE(call != nullptr);
      CHECK(call->name == "MessageBox");
      REQUIRE(call->args.size() == 2);
      const powerbuilder::ast::StringLit* const arg0 =
          as<powerbuilder::ast::StringLit>(call->args[0]->value);
      const powerbuilder::ast::StringLit* const arg1 =
          as<powerbuilder::ast::StringLit>(call->args[1]->value);
      REQUIRE(arg0 != nullptr);
      CHECK(arg0->value.empty());
      REQUIRE(arg1 != nullptr);
      CHECK(arg1->value == "Hello World");
    }
  }

  // Constructs no upstream example reaches: RELEASE, TYPE VARIABLES,
  // prototypes with a LIBRARY alias, an event forward declaration's TYPE
  // form, array bounds and a brace-list initializer, ENUM/DATE/TIME
  // literals, CHOOSE CASE's three case forms, every loop and try/catch,
  // GOTO+label, the embedded SQL statements, an ancestor `::` call, POST and
  // TRIGGER EVENT (either order), DESCRIBE both ways, and the AT-assignment.
  {
    const std::string path = std::string(CURSIV_TEST_DIR) + "/coverage.sra";

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    CHECK(as<powerbuilder::ast::Document>(result.value) != nullptr);
  }

  // `^` has its own precedence level, tighter than `*`/`/`, left to right
  // within itself (Appeon PowerScript Reference, "Operator precedence in
  // PowerBuilder expressions"): `a * b ^ c` is `a * (b ^ c)`, `a ^ b ^ c`
  // is `(a ^ b) ^ c`.
  {
    const std::string text =
        "$PBExportHeader$p.srf\n"
        "global function integer f1 ();\n"
        "integer a, b, c, x\n"
        "x = a * b ^ c\n"
        "x = a ^ b ^ c\n"
        "return x\n"
        "end function\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const powerbuilder::ast::Document* const doc =
        as<powerbuilder::ast::Document>(result.value);
    const powerbuilder::ast::FunctionBody* body = nullptr;
    if (doc != nullptr)
      for (powerbuilder::ast::Stmt* const item : doc->items)
        if ((body = as<powerbuilder::ast::FunctionBody>(item)) != nullptr)
          break;
    REQUIRE(body != nullptr);
    REQUIRE(body->body.size() == 4);

    const auto* const assign1 =
        as<powerbuilder::ast::AssignStmt>(body->body[1]);
    const auto* const mul =
        assign1 != nullptr && assign1->rhs.size() == 1
            ? as<powerbuilder::ast::BinaryExpr>(assign1->rhs[0])
            : nullptr;
    const auto* const pow1 = mul != nullptr
                                 ? as<powerbuilder::ast::BinaryExpr>(mul->right)
                                 : nullptr;
    REQUIRE(mul != nullptr);
    CHECK(mul->op == powerbuilder::ast::Operator::multiply);
    REQUIRE(pow1 != nullptr);
    CHECK(pow1->op == powerbuilder::ast::Operator::power);

    const auto* const assign2 =
        as<powerbuilder::ast::AssignStmt>(body->body[2]);
    const auto* const pow2 =
        assign2 != nullptr && assign2->rhs.size() == 1
            ? as<powerbuilder::ast::BinaryExpr>(assign2->rhs[0])
            : nullptr;
    const auto* const pow2Left =
        pow2 != nullptr ? as<powerbuilder::ast::BinaryExpr>(pow2->left)
                        : nullptr;
    REQUIRE(pow2 != nullptr);
    CHECK(pow2->op == powerbuilder::ast::Operator::power);
    REQUIRE(pow2Left != nullptr);
    CHECK(pow2Left->op == powerbuilder::ast::Operator::power);
  }

  // `event name(args)` in a body is an event call, with or without
  // arguments; in a type it is a forward declaration, with or without
  // parameters (PowerScript Reference, "Calling PowerScript events").
  {
    const std::string text =
        "$PBExportHeader$p.srf\n"
        "global function integer f1 ();\n"
        "event ue_custom()\n"
        "event ue_custom(1)\n"
        "return 1\n"
        "end function\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const powerbuilder::ast::Document* const doc =
        as<powerbuilder::ast::Document>(result.value);
    const powerbuilder::ast::FunctionBody* body = nullptr;
    if (doc != nullptr)
      for (powerbuilder::ast::Stmt* const item : doc->items)
        if ((body = as<powerbuilder::ast::FunctionBody>(item)) != nullptr)
          break;
    REQUIRE(body != nullptr);
    REQUIRE(body->body.size() == 3);
    for (std::size_t i = 0; i < 2; ++i) {
      const auto* const stmt = as<powerbuilder::ast::ExprStmt>(body->body[i]);
      const auto* const call =
          stmt != nullptr ? as<powerbuilder::ast::Call>(stmt->value) : nullptr;
      REQUIRE(call != nullptr);
      CHECK(call->name == "ue_custom");
      REQUIRE(call->isEvent);
      CHECK(call->args.size() == i);
    }
  }
  {
    const std::string text =
        "$PBExportHeader$w.srw\n"
        "global type w from window\n"
        "event ue_a ( )\n"
        "event ue_b ( integer x )\n"
        "end type\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const powerbuilder::ast::Document* const doc =
        as<powerbuilder::ast::Document>(result.value);
    const powerbuilder::ast::TypeDecl* type = nullptr;
    if (doc != nullptr)
      for (powerbuilder::ast::Stmt* const item : doc->items)
        if ((type = as<powerbuilder::ast::TypeDecl>(item)) != nullptr) break;
    REQUIRE(type != nullptr);
    REQUIRE(type->members.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
      const auto* const event =
          as<powerbuilder::ast::EventForwardDecl>(type->members[i]);
      REQUIRE(event != nullptr);
      REQUIRE(event->hasParens);
      CHECK(event->params.size() == i);
    }
  }

  // CREATE begins an expression whose type is no reserved word, and is a name
  // after a dot or EVENT. An action on the line of THEN needs no END IF.
  {
    const std::string text =
        "type w from window\n"
        "event create\n"
        "end type\n"
        "on w.create\n"
        "this.create = create transaction\n"
        "if a then &\n"
        "  b()\n"
        "if a then\n"
        "  if b then c() else d()\n"
        "end if\n"
        "end on\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const doc = as<powerbuilder::ast::Document>(result.value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->items.size() == 2);
    const auto* const type = as<powerbuilder::ast::TypeDecl>(doc->items[0]);
    REQUIRE(type != nullptr);
    REQUIRE(type->members.size() == 1);
    const auto* const event =
        as<powerbuilder::ast::VariableDecl>(type->members[0]);
    REQUIRE(event != nullptr);
    REQUIRE(event->isEventForm);
    REQUIRE(event->eventName->segments.size() == 1);
    CHECK(event->eventName->segments[0]->name == "create");

    const auto* const on = as<powerbuilder::ast::OnBody>(doc->items[1]);
    REQUIRE(on != nullptr);
    REQUIRE(on->target->segments.size() == 2);
    CHECK(on->target->segments[1]->name == "create");
    REQUIRE(on->body.size() == 3);

    const auto* const assign = as<powerbuilder::ast::AssignStmt>(on->body[0]);
    REQUIRE(assign != nullptr);
    REQUIRE(assign->rhs.size() == 1);
    const auto* const created =
        as<powerbuilder::ast::CreateExpr>(assign->rhs[0]);
    REQUIRE(created != nullptr);
    CHECK(created->type->name == "transaction");

    const auto* const continued = as<powerbuilder::ast::IfStmt>(on->body[1]);
    REQUIRE(continued != nullptr);
    CHECK(!continued->blockForm);
    CHECK(continued->thenBody.size() == 1);
    const auto* const block = as<powerbuilder::ast::IfStmt>(on->body[2]);
    REQUIRE(block != nullptr);
    CHECK(block->blockForm);
    REQUIRE(block->thenBody.size() == 1);
    const auto* const inner = as<powerbuilder::ast::IfStmt>(block->thenBody[0]);
    REQUIRE(inner != nullptr);
    CHECK(!inner->blockForm);
    CHECK(inner->elseBody.size() == 1);
  }
  // An SQL statement goes on to its semicolon.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "on w.open\n"
        "select a into :b from t where c = :d\nand e = :f;\n"
        "update t set a = :b where c = :d\nand e = :f;\n"
        "delete from t where c = :d\nand e = :f;\n"
        "insert into t (a, b) values (:c, :d) using sqlca;\n"
        "delete from t where a = :b using sqlca;\n"
        "update t set a = :b where c = :d using sqlca;\n"
        "end on\n");
    const auto* const doc = parsed.valueAs<powerbuilder::ast::Document>();
    REQUIRE(doc != nullptr);
    REQUIRE(doc->items.size() == 1);
    const auto* const on = as<powerbuilder::ast::OnBody>(doc->items[0]);
    REQUIRE(on != nullptr);
    REQUIRE(on->body.size() == 6);
    const auto* const select =
        as<powerbuilder::ast::SqlSelectStmt>(on->body[0]);
    REQUIRE(select != nullptr);
    REQUIRE(select->where != nullptr);
    CHECK(select->where->cond != nullptr);
    CHECK(as<powerbuilder::ast::SqlUpdateStmt>(on->body[1]) != nullptr);
    CHECK(as<powerbuilder::ast::SqlDeleteStmt>(on->body[2]) != nullptr);
    const auto* const insert =
        as<powerbuilder::ast::SqlInsertStmt>(on->body[3]);
    CHECK(insert != nullptr && insert->usingConn != nullptr);
    const auto* const erase = as<powerbuilder::ast::SqlDeleteStmt>(on->body[4]);
    CHECK(erase != nullptr && erase->usingConn != nullptr);
    const auto* const update =
        as<powerbuilder::ast::SqlUpdateStmt>(on->body[5]);
    CHECK(update != nullptr && update->usingConn != nullptr);
  }
  for (const std::string_view line :
       {"x = create", "x = create\nreturn", "create if", "create.x = 1",
        "goto create", "if a then\nb()", "if a then if b then c(); else"}) {
    const std::string text = "on w.open\n" + std::string(line) + "\nend on\n";
    const auto invalid =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("powerbuilder_grammar_test");
}
