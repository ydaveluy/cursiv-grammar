#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "native_regressions.hpp"
#include "parse_options.hpp"
#include "rexx/CoreServices.hpp"
#include "rexx/ast.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every example, and check the tree.

#include <string>
#include <type_traits>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

// test_concatenation.rex has three say_ pairs per concatenation kind, in
// this order: `||` (explicit, comment, continuation), adjacency (abuttal,
// same three variations), a blank gap (blank, same three variations).
void check_concatenation(const rexx::ast::Block& doc) {
  const rexx::ast::Concat* kinds[9] = {};
  int seen = 0;
  for (const rexx::ast::Stmt* const stmt : doc.body) {
    const auto* const say = as<rexx::ast::SayStmt>(stmt);
    if (say == nullptr || say->value == nullptr) continue;
    if (const auto* const concat = as<rexx::ast::Concat>(say->value);
        concat != nullptr && seen < 9) {
      kinds[seen++] = concat;
    }
  }
  REQUIRE(seen == 9);
  for (int i = 0; i < 3; ++i) {
    const rexx::ast::Concat& c = *kinds[i];
    CHECK(c.explicitOp && !c.blank);
    CHECK(as<rexx::ast::StringLit>(c.left) != nullptr &&
          as<rexx::ast::StringLit>(c.right) != nullptr);
  }
  for (int i = 3; i < 6; ++i) {
    const rexx::ast::Concat& c = *kinds[i];
    CHECK(!c.explicitOp && !c.blank);
    CHECK(as<rexx::ast::StringLit>(c.left) != nullptr &&
          as<rexx::ast::Call>(c.right) != nullptr);
  }
  for (int i = 6; i < 9; ++i) {
    const rexx::ast::Concat& c = *kinds[i];
    CHECK(!c.explicitOp && c.blank);
    CHECK(as<rexx::ast::StringLit>(c.left) != nullptr &&
          as<rexx::ast::StringLit>(c.right) != nullptr);
  }
}

const rexx::ast::Assignment* find_assignment(const rexx::ast::Block& doc,
                                             std::string_view target) {
  for (const rexx::ast::Stmt* const stmt : doc.body) {
    const auto* const a = as<rexx::ast::Assignment>(stmt);
    if (a != nullptr && a->target == target) return a;
  }
  return nullptr;
}

// binary_good1's value is the binary string token itself; binary_bad1's is
// a string blank-concatenated with bare name `b`. Native-invalid bitstring
// attempts remain separate negative regressions.
void check_bitstring(const rexx::ast::Block& doc) {
  const rexx::ast::Assignment* const good1 =
      find_assignment(doc, "binary_good1");
  CHECK(good1 != nullptr && as<rexx::ast::BinaryLit>(good1->value) != nullptr);
  if (good1 != nullptr && as<rexx::ast::BinaryLit>(good1->value) != nullptr)
    CHECK(as<rexx::ast::BinaryLit>(good1->value)->text == "'1'b");

  const rexx::ast::Assignment* const bad1 = find_assignment(doc, "binary_bad1");
  const rexx::ast::Concat* const concat =
      bad1 != nullptr ? as<rexx::ast::Concat>(bad1->value) : nullptr;
  CHECK(concat != nullptr && !concat->explicitOp && concat->blank);
  if (concat != nullptr && !concat->explicitOp && concat->blank) {
    const auto* const left = as<rexx::ast::StringLit>(concat->left);
    const auto* const right = as<rexx::ast::NameRef>(concat->right);
    CHECK(left != nullptr && left->value == "0 1 0 1");
    CHECK(right != nullptr && right->name == "b");
  }
}

// tests/docs/coverage.rex: constructs the upstream corpus never exercises.
// A handful of readbacks, not every statement -- the point is that each
// kind of directive (create/assign/append/flag/nest) actually wrote
// what it was asked to, not a full walk of the document.
void check_coverage(const rexx::ast::Block& doc) {
  const rexx::ast::DoStmt* first_do = nullptr;
  const rexx::ast::SelectStmt* select = nullptr;
  const rexx::ast::ParseStmt* first_parse = nullptr;
  const rexx::ast::CallStmt* first_call = nullptr;
  for (const rexx::ast::Stmt* const stmt : doc.body) {
    if (first_do == nullptr) first_do = as<rexx::ast::DoStmt>(stmt);
    if (select == nullptr) select = as<rexx::ast::SelectStmt>(stmt);
    if (first_parse == nullptr) first_parse = as<rexx::ast::ParseStmt>(stmt);
    if (first_call == nullptr) first_call = as<rexx::ast::CallStmt>(stmt);
  }

  // `do i = 1 to 10 by 2 for 3`: all three of TO/BY/FOR, via the counted
  // assignment.
  CHECK(first_do != nullptr && first_do->counter != nullptr &&
        first_do->counter->target == "i" && first_do->clauses.size() == 3);

  // `select ... when ... when ... otherwise ... end`.
  CHECK(select != nullptr && select->whens.size() == 2 &&
        select->hasOtherwise && select->otherwiseBody != nullptr);

  // `call foo 1, 2` (the first CallStmt) and `call on error name handler`
  // (the fourth): a plain call's bare arg list, and an on-condition's
  // handler name.
  CHECK(first_call != nullptr && first_call->target == "foo" &&
        first_call->args.size() == 2 && first_call->args[0]->value != nullptr &&
        first_call->args[1]->value != nullptr);
  int call_seen = 0;
  const rexx::ast::CallStmt* call_on = nullptr;
  for (const rexx::ast::Stmt* const stmt : doc.body) {
    const auto* const c = as<rexx::ast::CallStmt>(stmt);
    if (c == nullptr) continue;
    if (++call_seen == 4) call_on = c;
  }
  CHECK(call_on != nullptr && call_on->onCondition &&
        call_on->condition == "error" && call_on->handlerName == "handler");

  // `parse arg t1 . t2 'pat' (varpat) 3 =4 =(posvar) +5 +(relvar) -6
  // -(relvar2)`: every template item kind, in order.
  // t1 . t2 'pat' (varpat) 3 =4 =(posvar) +5 +(relvar) -6 -(relvar2)
  CHECK(first_parse != nullptr && first_parse->templates.size() == 1);
  if (first_parse != nullptr && first_parse->templates.size() == 1) {
    const rexx::ast::Template& tpl = *first_parse->templates[0];
    // t1 . t2 'pat' (varpat) 3 =4 =(posvar) +5 +(relvar) -6 -(relvar2)
    CHECK(tpl.items.size() == 12);
    if (tpl.items.size() == 12) {
      const auto kind_ok = [&](std::size_t i, auto* expected) {
        using Expected = std::remove_pointer_t<decltype(expected)>;
        return std::holds_alternative<Expected*>(tpl.items[i]);
      };
      CHECK(kind_ok(0, (rexx::ast::TplVar*)nullptr) &&
            kind_ok(1, (rexx::ast::TplDrop*)nullptr) &&
            kind_ok(2, (rexx::ast::TplVar*)nullptr) &&
            kind_ok(3, (rexx::ast::TplStringPattern*)nullptr) &&
            kind_ok(4, (rexx::ast::TplVarPattern*)nullptr) &&
            kind_ok(5, (rexx::ast::TplAbsPos*)nullptr) &&
            kind_ok(6, (rexx::ast::TplAbsPos*)nullptr) &&
            kind_ok(7, (rexx::ast::TplAbsPosVar*)nullptr) &&
            kind_ok(8, (rexx::ast::TplRelPos*)nullptr) &&
            kind_ok(9, (rexx::ast::TplRelPosVar*)nullptr) &&
            kind_ok(10, (rexx::ast::TplRelPos*)nullptr) &&
            kind_ok(11, (rexx::ast::TplRelPosVar*)nullptr));
    }
  }
}

// `f()` passes no argument; an omitted slot needs a comma beside it, so
// `f(,1)` holds two.
void check_argument_lists(const rexx::ast::Block& doc) {
  REQUIRE(doc.body.size() == 5);
  const auto call_args = [&](std::size_t i) -> int {
    const auto* const a = as<rexx::ast::Assignment>(doc.body[i]);
    const auto* const call =
        a != nullptr ? as<rexx::ast::Call>(a->value) : nullptr;
    return call != nullptr ? static_cast<int>(call->args.size()) : -1;
  };
  const auto stmt_args = [&](std::size_t i) -> int {
    const auto* const call = as<rexx::ast::CallStmt>(doc.body[i]);
    return call != nullptr ? static_cast<int>(call->args.size()) : -1;
  };
  CHECK(call_args(0) == 0);
  CHECK(call_args(1) == 2);
  CHECK(stmt_args(2) == 0);
  CHECK(stmt_args(3) == 0);
  CHECK(stmt_args(4) == 2);
}

// A long line reads in time linear in its length: a sign after an operand
// adds, and a word after it is a symbol, so `say a say b` is one clause.
void check_long_lines(const rexx::ast::Block& doc, int terms) {
  REQUIRE(doc.body.size() == 3);
  const auto* const say = as<rexx::ast::SayStmt>(doc.body[0]);
  const auto* const sum = as<rexx::ast::Assignment>(doc.body[1]);
  const auto* const words = as<rexx::ast::SayStmt>(doc.body[2]);
  int concats = 0;
  for (const auto* c = say != nullptr ? as<rexx::ast::Concat>(say->value)
                                      : nullptr;
       c != nullptr && c->blank; c = as<rexx::ast::Concat>(c->left))
    ++concats;
  int adds = 0;
  for (const auto* b = sum != nullptr ? as<rexx::ast::BinExpr>(sum->value)
                                      : nullptr;
       b != nullptr; b = as<rexx::ast::BinExpr>(b->left))
    ++adds;
  CHECK(concats == terms - 1);
  CHECK(adds == terms - 1);
  const auto* const last =
      words != nullptr ? as<rexx::ast::Concat>(words->value) : nullptr;
  const auto* const first =
      last != nullptr ? as<rexx::ast::Concat>(last->left) : nullptr;
  const auto* const said =
      first != nullptr ? as<rexx::ast::NameRef>(first->right) : nullptr;
  CHECK(said != nullptr && said->name == "say");
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<rexx::RexxCoreServices,
                                               rexx::RexxSharedCoreServices,
                                               rexx::install_core_module>();
  cursiv::test::expectCleanParse(*language.language.parser,
                                 "do i = 1 for 2 by 1 to 3\nsay i\nend\n");
  cursiv::test::expectCleanParse(*language.language.parser,
                                 "do i = 1 to 3 to 4\nsay i\nend\n");
  {
    auto doc = language.shared->documentFactory->fromString(
        "do i = 1 to 3 to 4\nsay i\nend\n", "file:///audit.rex",
        cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<rexx::RexxCoreServices,
                                               rexx::RexxSharedCoreServices,
                                               rexx::install_core_module>();

  rexx_native_regressions(language);
  rexx_parse_options::run(language.language);

  const std::string example1 = CURSIV_EXAMPLE_DIR "/example1.rex";
  const std::string bitstring = CURSIV_EXAMPLE_DIR "/test_bitstring.rex";
  const std::string concatenation =
      CURSIV_EXAMPLE_DIR "/test_concatenation.rex";

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/csmcliwr.rex";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // Keep each ParseResult alive while reading its AST and borrowed source
  // fields.
  {
    const std::string text = cursiv::test::readFile(example1);
    CHECK(!text.empty());
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, text, example1);
    const auto* doc = result.valueAs<rexx::ast::Block>();
    CHECK(doc != nullptr);
    if (doc != nullptr) CHECK(!doc->body.empty());
  }
  {
    const std::string text = cursiv::test::readFile(bitstring);
    CHECK(!text.empty());
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, text, bitstring);
    const auto* doc = result.valueAs<rexx::ast::Block>();
    CHECK(doc != nullptr);
    if (doc != nullptr) check_bitstring(*doc);
  }
  {
    const std::string text = cursiv::test::readFile(concatenation);
    CHECK(!text.empty());
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, text, concatenation);
    const auto* doc = result.valueAs<rexx::ast::Block>();
    CHECK(doc != nullptr);
    if (doc != nullptr) check_concatenation(*doc);
  }
  {
    const std::string coverage =
        std::string(CURSIV_TEST_DIR) + "/docs/coverage.rex";
    const std::string text = cursiv::test::readFile(coverage);
    CHECK(!text.empty());
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, text, coverage);
    const auto* doc = result.valueAs<rexx::ast::Block>();
    CHECK(doc != nullptr);
    if (doc != nullptr) check_coverage(*doc);
  }
  {
    const std::string text =
        "x = f()\ny = f(,1)\ncall g\ncall g()\ncall g ,2\n";
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "argument lists");
    const auto* doc = result.valueAs<rexx::ast::Block>();
    CHECK(doc != nullptr);
    if (doc != nullptr) check_argument_lists(*doc);
  }
  {
    constexpr int kTerms = 1000;
    std::string say = "say v0";
    std::string sum = "x = w0";
    for (int i = 1; i < kTerms; ++i) {
      say += " v" + std::to_string(i);
      sum += " + w" + std::to_string(i);
    }
    const std::string text = say + "\n" + sum + "\nsay a say b\n";
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "long lines");
    const auto* doc = result.valueAs<rexx::ast::Block>();
    CHECK(doc != nullptr);
    if (doc != nullptr) check_long_lines(*doc, kTerms);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("rexx_grammar_test");
}
