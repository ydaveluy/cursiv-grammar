#include <algorithm>
#include <string>
#include <string_view>

#include "c/ast.hpp"
#include "c/generated/C/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"

namespace {

void the_examples_parse() {
  constexpr unsigned depth = 8;
  std::string source = "void f(void) { x = ";
  for (unsigned i = 0; i < depth; ++i) source += "(a)(";
  source += 'b';
  source.append(depth, ')');
  source += "; }";

  const auto parser = c::generated::C::createParser();
  const auto result = cursiv::test::expectCleanParse(*parser, source);

  unsigned casts = 0;
  for (const auto* node : result.nodes()) {
    if (const auto* cast = cursiv::ast_cast<c::ast::CastExpr>(node)) {
      ++casts;
      CHECK(cast->parent &&
            result.cst().contains(cast->parent->cstNodeId, cast->cstNodeId));
    }
  }
  CHECK(casts == depth);
}

// `&&` joins two values after a name in parentheses, and gives the address of a
// label after a type.
void a_name_before_two_ampersands_is_a_value() {
  const auto parser = c::generated::C::createParser();
  const auto casts = [&](std::string_view expression) {
    const auto result = cursiv::test::expectCleanParse(
        *parser, "void f(void) { x = " + std::string(expression) + "; }");
    return std::ranges::count_if(result.nodes(), [](const auto* node) {
      return cursiv::ast_cast<c::ast::CastExpr>(node) != nullptr;
    });
  };
  CHECK(casts("(a) && b") == 0);
  CHECK(casts("(a) && b && c") == 0);
  CHECK(casts("(void *)&&b") == 1);
  CHECK(casts("(long)&&b") == 1);
  CHECK(casts("(a)&b") == 1);
  CHECK(casts("(true)&b") == 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  a_name_before_two_ampersands_is_a_value();
  return cursiv::test::report("c_cast_test");
}
