// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/ and tests/, check the tree, and
// probe the operator ladder's precedence.

#include <cstdio>
#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "mumath/CoreServices.hpp"
#include "mumath/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

// Renders an expression fully parenthesised, e.g. `(2 + (3 * 4))`, so a
// probe's shape can be asserted as one string.
std::string render(const cursiv::AstNode* n) {
  if (const auto* const b = as<mumath::ast::BinaryExpression>(n); b != nullptr)
    return "(" + render(b->left) + " " + std::string(b->op) + " " +
           render(b->right) + ")";
  if (const auto* const neg = as<mumath::ast::NegateExpression>(n);
      neg != nullptr)
    return "(-" + render(neg->operand) + ")";
  if (const auto* const pos = as<mumath::ast::PositiveExpression>(n);
      pos != nullptr)
    return "(+" + render(pos->operand) + ")";
  if (const auto* const not_ = as<mumath::ast::NotExpression>(n);
      not_ != nullptr)
    return "(NOT " + render(not_->operand) + ")";
  if (const auto* const num = as<mumath::ast::NumberLiteral>(n);
      num != nullptr) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%g", num->value);
    return buf;
  }
  if (const auto* const name = as<mumath::ast::NameExpression>(n);
      name != nullptr)
    return std::string(name->name);
  return "?";
}

// Every pair of adjacent levels in the binding-power table,
// tightest to loosest: `^`, unary +/-, `*`/`/`, +/-, comparison, NOT, AND,
// OR -- plus the regression a flat level would get backwards.
void check_precedence(const auto& language) {
  struct Probe {
    const char* stmt;
    const char* want;
  };
  static const Probe probes[] = {
      {"2+3*4", "(2 + (3 * 4))"},
      {"2*3^2", "(2 * (3 ^ 2))"},
      {"2^3^2", "(2 ^ (3 ^ 2))"},
      {"-2^2", "(-(2 ^ 2))"},
      {"-2*3", "((-2) * 3)"},
      {"2^-3", "(2 ^ (-3))"},
      {"2+-3", "(2 + (-3))"},
      {"+2^2", "(+(2 ^ 2))"},
      {"2+3=5", "((2 + 3) = 5)"},
      {"NOT A=B", "(NOT (A = B))"},
      {"NOT A AND B", "((NOT A) AND B)"},
      {"A AND B OR C", "((A AND B) OR C)"},
      {"A<=B AND A>=B", "((A <= B) AND (A >= B))"},
  };

  for (const Probe& p : probes) {
    const std::string text = std::string("X:") + p.stmt + ";";
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto* const program = as<mumath::ast::Program>(result.value);
    const auto* const asg =
        (program != nullptr && !program->statements.empty())
            ? as<mumath::ast::Assignment>(program->statements[0])
            : nullptr;
    const std::string got = asg != nullptr ? render(asg->expr) : "no-parse";
    CHECK(got == p.want);
  }
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<mumath::MumathCoreServices,
                                               mumath::MumathSharedCoreServices,
                                               mumath::install_core_module>();

  int total = 0;

  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<mumath::ast::Program>();
    CHECK(root != nullptr);
  }

  REQUIRE(total != 0);

  // constructs.mu: my own document, exercising operators and constructs
  // example1.mu does not. Never counted in `total`: only example/ is the
  // upstream corpus.
  int testDocs = 0;
  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".mu") continue;
    const std::filesystem::path& file = entry.path();
    ++testDocs;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    CHECK(as<mumath::ast::Program>(result.value) != nullptr);
  }
  REQUIRE(testDocs != 0);

  check_precedence(language);
  {
    // Soft Warehouse muSIMP-79, conditional exit and MATCH(EXIT), pp. 6/31.
    const std::string source =
        "FUNCTION atoms(x), WHEN ATOM(x), 1 EXIT, atoms(x) ENDFUN& "
        "LOOP WHEN A, EXIT ENDLOOP$ 2+3;";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* program = as<mumath::ast::Program>(result.value);
    const auto* function =
        program && program->statements.size() == 3
            ? as<mumath::ast::FunctionDefinition>(program->statements[0])
            : nullptr;
    const auto* when = function && function->body.size() == 2
                           ? as<mumath::ast::When>(function->body[0])
                           : nullptr;
    const auto* loop = program && program->statements.size() == 3
                           ? as<mumath::ast::Loop>(program->statements[1])
                           : nullptr;
    const auto* emptyExit = loop && loop->body.size() == 1
                                ? as<mumath::ast::When>(loop->body[0])
                                : nullptr;
    CHECK(function && function->name == "atoms" && when &&
          when->body.size() == 1 && when->parent == function && emptyExit &&
          emptyExit->body.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("mumath_grammar_test");
}
