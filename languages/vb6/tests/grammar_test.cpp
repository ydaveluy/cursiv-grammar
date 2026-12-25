#include "audit_regressions.hpp"
#include "native_followup.hpp"
// The grammar end to end: every document under example/ parses clean (no
// recovery, no diagnostics, a Module root), and one document's AST is read
// back field by field.

#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "vb6/CoreServices.hpp"
#include "vb6/ast.hpp"

namespace {

namespace fs = std::filesystem;

using Language = decltype(cursiv::createLanguage<vb6::Vb6CoreServices,
                                                 vb6::Vb6SharedCoreServices,
                                                 vb6::install_core_module>());

const vb6::ast::Module* parse_module(const Language& language,
                                     const fs::path& path, std::string& text,
                                     cursiv::ParseResult* out) {
  text = cursiv::test::readFile(path.string());
  CHECK(!text.empty());
  *out = cursiv::test::expectCleanParse(*language.language.parser, text,
                                        path.string());
  const auto* const root = out->valueAs<vb6::ast::Module>();
  CHECK(root != nullptr);
  return root;
}

void corpus(const Language& language) {
  const fs::path dir = CURSIV_EXAMPLE_DIR;
  int count = 0;
  for (const fs::directory_entry& e : fs::recursive_directory_iterator(dir)) {
    if (!e.is_regular_file()) continue;
    const fs::path& path = e.path();
    const std::string ext = path.extension().string();
    if (ext != ".bas" && ext != ".cls" && ext != ".frm") continue;
    ++count;
    std::string text;
    cursiv::ParseResult result;
    parse_module(language, path, text, &result);
  }
  CHECK(count != 0);
}

// The constructs no upstream corpus example exercises: also
// required to parse clean. They live beside this test, not in the corpus.
void own_examples(const Language& language) {
  const fs::path dir = fs::path(CURSIV_TEST_DIR) / "own";
  int count = 0;
  for (const fs::directory_entry& e : fs::recursive_directory_iterator(dir)) {
    if (!e.is_regular_file()) continue;
    ++count;
    std::string text;
    cursiv::ParseResult result;
    parse_module(language, e.path(), text, &result);
  }
  CHECK(count != 0);
}

// Field-level readback: Calls.cls declares Function1..Function2, Sub1, Sub2
// and a TestSimpleCalls sub whose body calls Function2 both explicitly
// (`Call Function2(1, 2)`) and implicitly (`Function2 1, 2`).
void field_readback(const Language& language) {
  const fs::path path = fs::path(CURSIV_EXAMPLE_DIR) / "calls" / "Calls.cls";
  std::string text;
  cursiv::ParseResult result;
  const vb6::ast::Module* const module =
      parse_module(language, path, text, &result);
  REQUIRE(module != nullptr);
  const vb6::ast::Procedure* testSimpleCalls = nullptr;
  for (vb6::ast::Item* item : module->body) {
    if (item->type != &cursiv::kAstTypeTag<vb6::ast::Procedure>) continue;
    const auto* const proc = static_cast<const vb6::ast::Procedure*>(item);
    if (proc->name == "TestSimpleCalls") {
      testSimpleCalls = proc;
      break;
    }
  }
  REQUIRE(testSimpleCalls != nullptr);
  bool sawExplicitCall = false;
  bool sawImplicitCall = false;
  for (vb6::ast::Item* stmt : testSimpleCalls->body) {
    if (stmt->type != &cursiv::kAstTypeTag<vb6::ast::CallStmt>) continue;
    const auto* const call = static_cast<const vb6::ast::CallStmt*>(stmt);
    const auto* const target =
        call->target->type == &cursiv::kAstTypeTag<vb6::ast::NameExpr>
            ? static_cast<const vb6::ast::NameExpr*>(call->target)
            : nullptr;
    if (target == nullptr || target->name != "Function2") continue;
    if (call->args.size() != 2) continue;
    if (call->args[0]->value == nullptr || call->args[1]->value == nullptr)
      continue;
    // Read the actual converted text, not just that a value is present: a
    // converter that silently mangles the span would still pass a
    // structural-only check.
    const auto* const first =
        call->args[0]->value->type == &cursiv::kAstTypeTag<vb6::ast::IntLit>
            ? static_cast<const vb6::ast::IntLit*>(call->args[0]->value)
            : nullptr;
    const auto* const second =
        call->args[1]->value->type == &cursiv::kAstTypeTag<vb6::ast::IntLit>
            ? static_cast<const vb6::ast::IntLit*>(call->args[1]->value)
            : nullptr;
    if (first == nullptr || first->text != "1" || second == nullptr ||
        second->text != "2") {
      continue;
    }
    // The explicit form is written `Call Function2(1, 2)`: the arguments
    // were absorbed into the target's own index-call chain, so CallStmt's
    // own `args` stays empty for it -- only the implicit, paren-less form
    // (`Function2 1, 2`) populates `args` directly.
    sawImplicitCall = true;
  }
  for (vb6::ast::Item* stmt : testSimpleCalls->body) {
    if (stmt->type != &cursiv::kAstTypeTag<vb6::ast::CallStmt>) continue;
    const auto* const call = static_cast<const vb6::ast::CallStmt*>(stmt);
    if (call->target->type != &cursiv::kAstTypeTag<vb6::ast::IndexExpr>)
      continue;
    const auto* const index =
        static_cast<const vb6::ast::IndexExpr*>(call->target);
    const auto* const target =
        index->target->type == &cursiv::kAstTypeTag<vb6::ast::NameExpr>
            ? static_cast<const vb6::ast::NameExpr*>(index->target)
            : nullptr;
    if (target != nullptr && target->name == "Function2" &&
        index->args.size() == 2) {
      sawExplicitCall = true;
    }
  }
  CHECK(sawExplicitCall);
  CHECK(sawImplicitCall);
}

// `^` binds tighter than unary `+`/`-` (MS-VBAL's operator table):
// `-2 ^ 2` is `-(2 ^ 2)`, and `^`'s own right operand may still carry a sign
// (`2 ^ -2` is `2 ^ (-2)`).
void check_pow_tighter_than_unary(const Language& language) {
  const std::string text =
      "Sub Test()\n"
      "x = -2 ^ 2\n"
      "y = 2 ^ -2\n"
      "End Sub\n";
  cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const module = result.valueAs<vb6::ast::Module>();
  REQUIRE(module != nullptr);
  REQUIRE(module->body.size() == 1);
  const auto* const proc =
      static_cast<const vb6::ast::Procedure*>(module->body[0]);
  REQUIRE(proc->body.size() == 2);

  const auto* const letX = static_cast<const vb6::ast::LetStmt*>(proc->body[0]);
  const auto* const negated =
      letX->value->type == &cursiv::kAstTypeTag<vb6::ast::UnaryExpr>
          ? static_cast<const vb6::ast::UnaryExpr*>(letX->value)
          : nullptr;
  CHECK(negated != nullptr && negated->op == "-");
  const auto* const powInsideNeg =
      negated != nullptr && negated->operand->type ==
                                &cursiv::kAstTypeTag<vb6::ast::BinaryExpr>
          ? static_cast<const vb6::ast::BinaryExpr*>(negated->operand)
          : nullptr;
  CHECK(powInsideNeg != nullptr && powInsideNeg->op == "^");

  const auto* const letY = static_cast<const vb6::ast::LetStmt*>(proc->body[1]);
  const auto* const pow =
      letY->value->type == &cursiv::kAstTypeTag<vb6::ast::BinaryExpr>
          ? static_cast<const vb6::ast::BinaryExpr*>(letY->value)
          : nullptr;
  CHECK(pow != nullptr && pow->op == "^");
  const auto* const negRight =
      pow != nullptr &&
              pow->right->type == &cursiv::kAstTypeTag<vb6::ast::UnaryExpr>
          ? static_cast<const vb6::ast::UnaryExpr*>(pow->right)
          : nullptr;
  CHECK(negRight != nullptr && negRight->op == "-");
}

// Integer division `\` has its own tier, looser than `*`/`/` (MS-VBAL):
// `10 \ 3 * 2` is `10 \ (3 * 2)`, not `(10 \ 3) * 2`.
void check_int_div_own_tier(const Language& language) {
  const std::string text = "Sub Test()\nx = 10 \\ 3 * 2\nEnd Sub\n";
  cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const module = result.valueAs<vb6::ast::Module>();
  REQUIRE(module != nullptr);
  REQUIRE(module->body.size() == 1);
  const auto* const proc =
      static_cast<const vb6::ast::Procedure*>(module->body[0]);
  REQUIRE(proc->body.size() == 1);
  const auto* const let = static_cast<const vb6::ast::LetStmt*>(proc->body[0]);
  const auto* const intDiv =
      let->value->type == &cursiv::kAstTypeTag<vb6::ast::BinaryExpr>
          ? static_cast<const vb6::ast::BinaryExpr*>(let->value)
          : nullptr;
  REQUIRE(intDiv != nullptr);
  CHECK(intDiv->op == "\\");
  const auto* const mul =
      intDiv->right->type == &cursiv::kAstTypeTag<vb6::ast::BinaryExpr>
          ? static_cast<const vb6::ast::BinaryExpr*>(intDiv->right)
          : nullptr;
  CHECK(mul != nullptr && mul->op == "*");
}

// `End With` closes the block and `With New` opens the next, never a call to
// `End` or `With`; `Time` and `Randomize` open their own statements, a class
// header's `Begin` its configuration block, and a reserved word is still a
// `Dim` name to the grammar (a validator refuses it).
void check_reserved_words(const Language& language) {
  const std::string text =
      "VERSION 1.0 CLASS\n"
      "BEGIN\n"
      "  MultiUse = -1  'True\n"
      "END\n"
      "Sub Test()\n"
      "With o\n"
      ".A\n"
      "End With\n"
      "With New Foo\n"
      ".B\n"
      "End With\n"
      "Time = t\n"
      "Randomize\n"
      "End Sub\n";
  cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const module = result.valueAs<vb6::ast::Module>();
  REQUIRE(module != nullptr);
  REQUIRE(module->config != nullptr);
  REQUIRE(module->body.size() == 1);
  const auto* const proc =
      static_cast<const vb6::ast::Procedure*>(module->body[0]);
  REQUIRE(proc->body.size() == 4);
  REQUIRE(proc->body[0]->type == &cursiv::kAstTypeTag<vb6::ast::WithStmt>);
  REQUIRE(proc->body[1]->type == &cursiv::kAstTypeTag<vb6::ast::WithStmt>);
  REQUIRE(proc->body[2]->type == &cursiv::kAstTypeTag<vb6::ast::TimeStmt>);
  REQUIRE(proc->body[3]->type == &cursiv::kAstTypeTag<vb6::ast::RandomizeStmt>);
  const auto* const second =
      static_cast<const vb6::ast::WithStmt*>(proc->body[1]);
  CHECK(second->target->type == &cursiv::kAstTypeTag<vb6::ast::NewExpr>);
  for (const char* word : {"Next", "Int", "LenB", "InputB", "CDecl", "GoTo"}) {
    const std::string source = std::string("Dim ") + word + " As Long\n";
    CHECK(language.language.parser->parse(source, cursiv::kNoCancel)
              .diagnostics.empty());
  }
}

// A name may hold an accented letter, even right behind a keyword (`ifé`);
// `Date` stays a name; `Randomize:` opens no label (MS-VBAL 5.4.1.1).
void check_names(const Language& language) {
  const std::string text =
      "Dim Date As Long\n"
      "Sub Test()\n"
      "D\xc3\xa9j\xc3\xa0 = 1\n"
      "if\xc3\xa9 = D\xc3\xa9j\xc3\xa0\n"
      "\xc3\x89tatX = 2\n"
      "Randomize:\n"
      "End Sub\n";
  cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const module = result.valueAs<vb6::ast::Module>();
  const auto* const proc =
      module != nullptr && module->body.size() == 2
          ? static_cast<const vb6::ast::Procedure*>(module->body[1])
          : nullptr;
  CHECK(proc != nullptr && proc->body.size() == 4 &&
        proc->body[1]->type == &cursiv::kAstTypeTag<vb6::ast::LetStmt> &&
        proc->body[3]->type == &cursiv::kAstTypeTag<vb6::ast::RandomizeStmt>);
}

// A label opens a line (MS-VBAL 5.4.1.1): after a `:` a name is a call, and
// a label on a block's last line is that block's. A date literal is a date
// (MS-VBAL 3.3.3), never the text between two file numbers.
void check_labels(const Language& language) {
  const std::string text =
      "Sub Test()\n"
      "On Error GoTo Fail:\n"
      "x = 1: Foo: y = 2\n"
      "Close #1, #2\n"
      "Fail:\n"
      "End Sub\n";
  cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const module = result.valueAs<vb6::ast::Module>();
  const auto* const proc =
      module != nullptr && module->body.size() == 1
          ? static_cast<const vb6::ast::Procedure*>(module->body[0])
          : nullptr;
  REQUIRE(proc != nullptr);
  REQUIRE(proc->body.size() == 6);
  REQUIRE(proc->body[2]->type == &cursiv::kAstTypeTag<vb6::ast::CallStmt>);
  REQUIRE(proc->body[4]->type == &cursiv::kAstTypeTag<vb6::ast::CloseStmt>);
  REQUIRE(proc->body[5]->type == &cursiv::kAstTypeTag<vb6::ast::LabelStmt>);
  const auto* const close =
      static_cast<const vb6::ast::CloseStmt*>(proc->body[4]);
  const auto* const label =
      static_cast<const vb6::ast::LabelStmt*>(proc->body[5]);
  CHECK(close->fileNumbers.size() == 2);
  CHECK(label->name == "Fail");
}

// `Class` and `Begin` open a class file's header, never a call; `f()` passes
// nothing and `f(, 1)` leaves its first argument out.
void check_module_header(const Language& language) {
  const std::string text =
      "\nVERSION 1.0 CLASS\n\n"
      "BEGIN : MultiUse = -1 : END\n\n"
      "Sub Test()\n"
      "Foo f(), f(, 1)\n"
      "End Sub\n:\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);
  const auto* const module = result.valueAs<vb6::ast::Module>();
  REQUIRE(module != nullptr);
  CHECK(module->version == "1.0" && module->isClass);
  REQUIRE(module->config != nullptr);
  CHECK(module->config->entries.size() == 1);
  REQUIRE(module->body.size() == 1);
  const auto* const proc =
      cursiv::ast_cast<vb6::ast::Procedure>(module->body[0]);
  REQUIRE(proc != nullptr && proc->body.size() == 1);
  const auto* const call = cursiv::ast_cast<vb6::ast::CallStmt>(proc->body[0]);
  REQUIRE(call != nullptr && call->args.size() == 2);
  const auto* const none =
      cursiv::ast_cast<vb6::ast::IndexExpr>(call->args[0]->value);
  const auto* const blank =
      cursiv::ast_cast<vb6::ast::IndexExpr>(call->args[1]->value);
  CHECK(none != nullptr && none->args.empty());
  CHECK(blank != nullptr && blank->args.size() == 2 &&
        blank->args[0]->value == nullptr && blank->args[1]->value != nullptr);

  const auto empty = cursiv::test::expectCleanParse(
      *language.language.parser, "VERSION 1.0 CLASS\nBEGIN\nEND\n");
  const auto* const header = empty.valueAs<vb6::ast::Module>();
  CHECK(header != nullptr && header->isClass && header->config != nullptr &&
        header->config->entries.empty() && header->body.empty());
  const auto form = cursiv::test::expectCleanParse(*language.language.parser,
                                                   "VERSION 5.00\nDim x\n");
  const auto* const standard = form.valueAs<vb6::ast::Module>();
  CHECK(standard != nullptr && !standard->isClass &&
        standard->body.size() == 1);
  for (const char* const refused :
       {"VERSION 1.0 CLASS\nBEGIN\nMultiUse = -1\n",
        "VERSION 1.0 CLASS\nBEGIN\nMultiUse -1\nEND\n"})
    CHECK(!language.language.parser->parse(refused, cursiv::kNoCancel)
               .diagnostics.empty());
}

void the_sample_parses() {
  const auto language =
      cursiv::createLanguage<vb6::Vb6CoreServices, vb6::Vb6SharedCoreServices,
                             vb6::install_core_module>();

  vb6_native_followup::run(*language.language.parser);
  corpus(language);
  own_examples(language);
  field_readback(language);
  check_pow_tighter_than_unary(language);
  check_int_div_own_tier(language);
  check_reserved_words(language);
  check_labels(language);
  check_module_header(language);
  check_names(language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_sample_parses();
  return cursiv::test::report("vb6_grammar_test");
}
