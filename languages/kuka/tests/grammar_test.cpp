// The grammar's smoke test: every document under example/ (the upstream
// corpus) parses clean, so do the documents of my own under tests/ that
// exercise constructs the one-file corpus never reaches, and a few real
// field values read back correctly -- a converter that silently gave the
// wrong value would still pass a structural-only check.

#include <deque>
#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "kuka/CoreServices.hpp"
#include "kuka/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void check_clean(const cursiv::Parser& parser,
                 const std::filesystem::path& path, std::string* text_out) {
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(parser, text, path.filename().string());

  REQUIRE(result.value->type == &cursiv::kAstTypeTag<kuka::ast::Module>);
  if (text_out != nullptr) *text_out = text;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<kuka::KukaCoreServices,
                                               kuka::KukaSharedCoreServices,
                                               kuka::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  {
    const auto r = cursiv::test::expectCleanParse(
        parser, "DEF p()\nx=TRUE\ny=false\nFOR i=1 TO 2\n\nx=1\nENDFOR\nEND\n");
    unsigned booleans = 0;
    for (const auto* n : r.nodes())
      booleans += cursiv::ast_cast<kuka::ast::BoolLit>(n) != nullptr;

    CHECK(booleans == 2);
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(parser, "DEF p()\ns=$DATE.SEC\nEND\n");
    bool field = false;
    for (const auto* n : r.nodes())
      if (const auto* ref = cursiv::ast_cast<kuka::ast::VarRef>(n))
        field = field || (ref->path.size() == 2 && ref->path[1]->id == "SEC");
    CHECK(field);
  }
  {
    // Blank lines stand anywhere around declarations and statements.
    const auto r = cursiv::test::expectCleanParse(
        parser,
        "DEF a()\n\nINT i\n\n\nDECL INT j\n\n\ni=1\n\nj=2\n\nEND\n"
        "DEF b()\n\n\nEND\nDEFFCT INT c()\nRETURN 1\nENDFCT\n");
    const auto* routines = r.valueAs<kuka::ast::Module>()->routines;
    REQUIRE(routines != nullptr);
    REQUIRE(routines->subs.size() == 2);
    const auto* main = routines->main;
    CHECK(main->data.size() == 2 && main->body.size() == 2);
    CHECK(routines->subs[0]->data.empty() && routines->subs[0]->body.empty());
    CHECK(routines->subs[1]->data.empty());
    REQUIRE(routines->subs[1]->body.size() == 1);
    CHECK(as<kuka::ast::ReturnStmt>(routines->subs[1]->body[0]) != nullptr);
  }
  for (const auto source :
       {"DEF IF()\nEND\n", "DEF p()\nDECL INT TRUE\nEND\n"}) {
    const auto r = parser.parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const auto r = parser.parse(
        "DEF p()\nx=9999999999999999999999999999999999999999999999\nEND\n",
        cursiv::kNoCancel);
    REQUIRE(!r.diagnostics.empty());
    const auto v = cursiv::test::validationHelper(language.language,
                                                  "DEF p(Name,name)\nEND\n");
    CHECK(v.diagnostics.size() >= 2);
  }
  int count = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".kuka")
      continue;
    check_clean(parser, entry.path(), nullptr);
    ++count;
  }
  REQUIRE(count != 0);

  for (const char* name :
       {"datamodule.kuka", "motions.kuka", "control_flow.kuka",
        "interrupts.kuka", "functions.kuka"}) {
    check_clean(parser, std::filesystem::path(CURSIV_TEST_DIR) / name, nullptr);
  }

  // declarationsText kept alive in this scope: every string_view in the tree
  // built from it points into this buffer.
  std::string declarationsText;
  check_clean(parser,
              std::filesystem::path(CURSIV_TEST_DIR) / "declarations.kuka",
              &declarationsText);

  // Read real values back out of it.
  const cursiv::ParseResult result =
      parser.parse(declarationsText, cursiv::kNoCancel);
  const auto* module = as<kuka::ast::Module>(result.value);
  REQUIRE(module != nullptr);
  REQUIRE(module->data == nullptr);
  REQUIRE(module->routines != nullptr);

  const kuka::ast::Routine* routine = module->routines->main;
  REQUIRE(routine != nullptr);
  CHECK(routine->name == "decls");
  REQUIRE(!routine->isFunction);
  REQUIRE(routine->data.size() == 12);
  REQUIRE(routine->body.size() == 8);

  const auto assign_value = [&](std::size_t i) -> const kuka::ast::Expr* {
    const auto* stmt = as<kuka::ast::ExprStmt>(routine->body[i]);
    if (stmt == nullptr) return nullptr;
    const auto* assign = as<kuka::ast::Assign>(stmt->value);
    if (assign == nullptr) return nullptr;
    return assign->value;
  };

  const auto* first = as<kuka::ast::ExprStmt>(routine->body[0]);
  REQUIRE(first != nullptr);
  const auto* firstAssign = as<kuka::ast::Assign>(first->value);
  REQUIRE(firstAssign != nullptr);
  const auto* target = as<kuka::ast::VarRef>(firstAssign->target);
  REQUIRE(target != nullptr);
  REQUIRE(target->path.size() == 1);
  CHECK(target->path[0]->id == "i");

  const auto* hexLit = as<kuka::ast::IntLit>(assign_value(5));
  REQUIRE(hexLit != nullptr);
  CHECK(hexLit->value == 31);

  const auto* binLit = as<kuka::ast::IntLit>(assign_value(6));
  REQUIRE(binLit != nullptr);
  CHECK(binLit->value == 5);

  const auto* escLit = as<kuka::ast::CharLit>(assign_value(7));
  REQUIRE(escLit != nullptr);
  CHECK(escLit->value == "\n");

  // A motion target climbs only its own operator (`:`) bare, but a
  // parenthesized operand still reaches the full expression grammar -- and a
  // bare `+` at that position is refused.
  std::deque<cursiv::ParseResult> targets;
  const auto motion_target =
      [&](const std::string& text) -> const kuka::ast::Expr* {
    const cursiv::ParseResult& r = targets.emplace_back(
        cursiv::test::expectCleanParse(parser, text, text));
    const auto* mod = as<kuka::ast::Module>(r.value);
    if (mod == nullptr || mod->routines == nullptr) return nullptr;
    const auto* motion =
        as<kuka::ast::MotionStmt>(mod->routines->main->body[0]);
    return motion != nullptr ? motion->target : nullptr;
  };

  const auto* geomTarget = as<kuka::ast::BinaryExpr>(
      motion_target("DEF t()\nDECL INT a\nDECL INT b\n"
                    "PTP a:b\nEND\n"));
  REQUIRE(geomTarget != nullptr);
  CHECK(geomTarget->op == kuka::ast::Op::geom);

  const auto* parenTarget = as<kuka::ast::BinaryExpr>(
      motion_target("DEF t()\nDECL INT a\nDECL INT b\n"
                    "PTP (a + b)\nEND\n"));
  REQUIRE(parenTarget != nullptr);
  CHECK(parenTarget->op == kuka::ast::Op::add);

  {
    const cursiv::ParseResult r = parser.parse(
        "DEF t()\nDECL INT a\nDECL INT b\nPTP a + b\nEND\n", cursiv::kNoCancel);
    CHECK(r.cst().recovered() || !r.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("kuka_grammar_test");
}
