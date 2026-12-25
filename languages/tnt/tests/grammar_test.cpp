#include "native_regressions.hpp"
// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "tnt/CoreServices.hpp"
#include "tnt/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

// Renders an expression fully parenthesised, e.g. `(a+(b*c))`, so a probe's
// shape can be asserted as one string.
std::string render(const cursiv::AstNode* n) {
  if (const auto* const b = as<tnt::ast::BinaryExpression>(n); b != nullptr)
    return "(" + render(b->left) +
           (b->op == tnt::ast::BinaryOp::add ? "+" : "*") + render(b->right) +
           ")";
  if (const auto* const v = as<tnt::ast::Variable>(n); v != nullptr) {
    std::string s(v->letter);
    s.append(v->primes, '\'');
    return s;
  }
  if (const auto* const num = as<tnt::ast::NumberLiteral>(n); num != nullptr)
    return "0";
  if (const auto* const g = as<tnt::ast::GroupedExpression>(n); g != nullptr)
    return render(g->expression);
  if (const auto* successor = as<tnt::ast::SuccessorExpression>(n))
    return std::string(successor->count, 'S') + render(successor->expression);
  return "?";
}

// Unparenthesized arithmetic keeps ordinary precedence during recovery.
void check_precedence(const auto& language,
                      const std::filesystem::path& test_dir) {
  const cursiv::ParseResult probe =
      language.language.parser->parse("a+b*c=a", cursiv::kNoCancel);
  const auto* const eq = as<tnt::ast::Equation>(probe.value);
  const std::string got = eq != nullptr ? render(eq->left) : "no-parse";
  CHECK(got == "(a+(b*c))");

  const std::filesystem::path path = test_dir / "unparenthesized.tnt";

  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto* const eq2 = as<tnt::ast::Equation>(result.value);
  REQUIRE(eq2 != nullptr);
  const std::string left = render(eq2->left);
  const std::string right = render(eq2->right);
  CHECK(left == "(Sa'+(b*c))" && right == "((b*c)+Sa')");
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<tnt::TntCoreServices, tnt::TntSharedCoreServices,
                             tnt::install_core_module>();

  int total = 0;

  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    ++total;
    const std::filesystem::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const cursiv::AstNode* const root = result.value;
    CHECK(root != nullptr && cursiv::ast_cast<tnt::ast::Formula>(root));
  }

  REQUIRE(total != 0);

  check_precedence(language, CURSIV_TEST_DIR);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_regressions::run();
  the_examples_parse();
  return cursiv::test::report("tnt_grammar_test");
}
