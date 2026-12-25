// The smoke test of the language: every document under example/ parses clean
// into a Proposition, and connectives.ctl's tree matches the precedence of
// CTL's four connectives.

#include <filesystem>
#include <string>

#include "ctl/CoreServices.hpp"
#include "ctl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

const char* opSym(ctl::ast::BinaryOp op) {
  switch (op) {
    case ctl::ast::BinaryOp::conjunction:
      return "∧";
    case ctl::ast::BinaryOp::disjunction:
      return "∨";
    case ctl::ast::BinaryOp::implication:
      return "⇒";
    case ctl::ast::BinaryOp::biconditional:
      return "⇔";
  }
  return "?";
}

// Renders a formula fully parenthesised, e.g. `((p∧q)∨r)`, so a
// probe's shape can be asserted as one string. Top/Bottom/Not use ASCII
// markers (T, F, ~) since ATOMIC names are lowercase-only and cannot clash.
std::string render(const cursiv::AstNode* n) {
  if (const auto* const b = as<ctl::ast::BinaryProp>(n); b != nullptr)
    return "(" + render(b->left) + opSym(b->op) + render(b->right) + ")";
  if (const auto* const a = as<ctl::ast::AtomicProp>(n); a != nullptr)
    return std::string(a->name);
  if (as<ctl::ast::Top>(n) != nullptr) return "T";
  if (as<ctl::ast::Bottom>(n) != nullptr) return "F";
  if (const auto* const not_ = as<ctl::ast::Not>(n); not_ != nullptr)
    return "~" + render(not_->operand);
  if (const auto* const g = as<ctl::ast::Grouped>(n); g != nullptr)
    return render(g->inner);
  if (const auto* const t = as<ctl::ast::Quantified>(n); t != nullptr)
    return std::string(t->quantifier == ctl::ast::PathQuantifier::inevitable
                           ? "A"
                           : "E") +
           render(t->path);
  if (const auto* const t = as<ctl::ast::UnaryTemporal>(n); t != nullptr) {
    const char* modalities[] = {"X", "F", "G"};
    return std::string(modalities[static_cast<unsigned>(t->modality)]) +
           render(t->operand);
  }
  if (const auto* const t = as<ctl::ast::BinaryTemporal>(n); t != nullptr)
    return "[" + render(t->left) +
           (t->relation == ctl::ast::TemporalRelation::until ? "U" : "R") +
           render(t->right) + "]";
  return "?";
}

// Every pair of adjacent levels in CTL's connective precedence (AND, OR,
// IMPLIES, IFF, tightest to loosest), plus the regression a
// flat single level would get backwards.
void check_precedence() {
  const auto language =
      cursiv::createLanguage<ctl::CtlCoreServices, ctl::CtlSharedCoreServices,
                             ctl::install_core_module>();

  struct Probe {
    const char* formula;
    const char* want;
  };
  static const Probe probes[] = {
      {"p∧q∨r", "((p∧q)∨r)"},
      {"p∨q⇒r", "((p∨q)⇒r)"},
      {"p⇒q⇔r", "((p⇒q)⇔r)"},
      {"p⇒q∧r", "(p⇒(q∧r))"},
  };

  for (const Probe& p : probes) {
    const cursiv::ParseResult result =
        language.language.parser->parse(p.formula, cursiv::kNoCancel);
    const std::string got = render(result.value);
    CHECK(got == p.want);
  }
}

void check_native_forms() {
  const auto language =
      cursiv::createLanguage<ctl::CtlCoreServices, ctl::CtlSharedCoreServices,
                             ctl::install_core_module>();
  struct Probe {
    const char* text;
    const char* tree;
  };
  for (const Probe p : {Probe{"p_1 and _busy", "(p_1∧_busy)"},
                        {"Close or Error", "(Close∨Error)"},
                        {"true & false", "(T∧F)"},
                        {"true_1", "true_1"},
                        {"notp", "notp"},
                        {"\"A\"", "A"},
                        {"not p", "~p"},
                        {"~p", "~p"},
                        {"\"a b\"", "a b"},
                        {"\"a\\\"b\"", "a\\\"b"},
                        {"\"\"", ""},
                        {"A X p", "AXp"},
                        {"E G p", "EGp"},
                        {"AF p", "AFp"},
                        {"A[p U q]", "A[pUq]"},
                        {"E(p R q)", "E[pRq]"},
                        {"A(p U q)", "A[pUq]"},
                        {"E[p R q]", "E[pRq]"},
                        {"p --> q", "(p⇒q)"},
                        {"AXp", "AXp"},
                        {"A (X p)", "AXp"},
                        {"E ((G p))", "EGp"}}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, p.text);

    CHECK(render(parsed.value) == p.tree);
  }
  for (const auto& [text, code] : {std::pair{"A", "ctl.operand"},
                                   {"E", "ctl.operand"},
                                   {"not", "ctl.operand"},
                                   {"X p", "ctl.quantifier"},
                                   {"A p", "ctl.path"},
                                   {"A X X p", "ctl.state"},
                                   {"p and X q", "ctl.state"},
                                   {"A(p U X q)", "ctl.state"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto diagnostics =
        cursiv::test::validationHelper(language.language, text).diagnostics;
    bool found = false;
    for (const auto& diagnostic : diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == code)
        found = true;
    }

    CHECK(found);
  }
}

// connectives.ctl mixes all three boundaries in one formula: the root must
// be the (loosest) implication, not the last-written (rightmost) ∧ a
// flat single level would produce.
void check_connectives(const std::filesystem::path& test_dir) {
  const auto language =
      cursiv::createLanguage<ctl::CtlCoreServices, ctl::CtlSharedCoreServices,
                             ctl::install_core_module>();

  const std::filesystem::path path = test_dir / "connectives.ctl";

  const std::string text = cursiv::test::readFile(path.string());
  CHECK(!text.empty());

  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto* const top = as<ctl::ast::BinaryProp>(result.value);
  REQUIRE(top != nullptr);
  CHECK(top->op == ctl::ast::BinaryOp::implication);

  const auto* const topLeft = as<ctl::ast::BinaryProp>(top->left);
  REQUIRE(topLeft != nullptr);
  CHECK(topLeft->op == ctl::ast::BinaryOp::disjunction);
  const auto* const orLeft = as<ctl::ast::BinaryProp>(topLeft->left);
  REQUIRE(orLeft != nullptr);
  CHECK(orLeft->op == ctl::ast::BinaryOp::conjunction);
  CHECK(as<ctl::ast::Quantified>(orLeft->left) != nullptr);    // AXp
  CHECK(as<ctl::ast::Quantified>(orLeft->right) != nullptr);   // EGq
  CHECK(as<ctl::ast::Quantified>(topLeft->right) != nullptr);  // AFr

  const auto* const topRight = as<ctl::ast::BinaryProp>(top->right);
  REQUIRE(topRight != nullptr);
  CHECK(topRight->op == ctl::ast::BinaryOp::conjunction);
  CHECK(as<ctl::ast::Quantified>(topRight->right) != nullptr);  // E[q U ~r]
  const auto* const rightLeft = as<ctl::ast::BinaryProp>(topRight->left);
  REQUIRE(rightLeft != nullptr);
  CHECK(rightLeft->op == ctl::ast::BinaryOp::conjunction);
  CHECK(as<ctl::ast::Quantified>(rightLeft->right) != nullptr);  // A[p U q]
  CHECK(as<ctl::ast::Grouped>(rightLeft->left) != nullptr);      // (T<=>~F)
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ctl::CtlCoreServices, ctl::CtlSharedCoreServices,
                             ctl::install_core_module>();

  int seen = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    ++seen;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const cursiv::AstNode* const root = result.value;
    REQUIRE(root != nullptr);
    CHECK(root->type->derivesFrom(&cursiv::kAstTypeTag<ctl::ast::Proposition>));
  }
  REQUIRE(seen != 0);

  check_native_forms();
  check_precedence();
  check_connectives(CURSIV_TEST_DIR);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ctl_grammar_test");
}
