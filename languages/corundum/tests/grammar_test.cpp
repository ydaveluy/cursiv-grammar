// The grammar lane: the upstream sample and a fixture exercising constructs
// the sample does not use both parse clean, and a few field values come back
// as written -- not merely a shape check.

#include <string>

#include "corundum/CoreServices.hpp"
#include "corundum/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const std::string sample =
      cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/test.rb");
  REQUIRE(!sample.empty());

  const std::string fixture =
      cursiv::test::readFile(CURSIV_TEST_DIR "/fixtures/constructs.rb");
  REQUIRE(!fixture.empty());

  auto language = cursiv::createLanguage<corundum::CorundumCoreServices,
                                         corundum::CorundumSharedCoreServices,
                                         corundum::install_core_module>();

  {
    using namespace corundum::ast;
    const auto& parser = *language.language.parser;
    const auto result =
        cursiv::test::expectCleanParse(parser, "send arg = (12.5)\n");
    const auto* root = as<Block>(result.value);
    const auto* call = root && root->statements.size() == 1
                           ? as<Call>(root->statements[0])
                           : nullptr;
    const auto* arg =
        call && call->args.size() == 1 ? as<NamedArg>(call->args[0]) : nullptr;
    const auto* value = arg ? as<FloatLit>(arg->value) : nullptr;

    REQUIRE(call);
    CHECK(call->name == "send");
    REQUIRE(arg);
    CHECK(arg->name == "arg");
    REQUIRE(value);
    CHECK(value->value == 12.5);
    const auto invalid = parser.parse("send() = 12.5\n", cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }

  {
    // The author's comparison_list groups its right-recursive conditions
    // independently of the general rvalue operator ladder.
    const std::string source = "if a < b | c < d & e < f\n  x = 1\nend\n";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = as<corundum::ast::Block>(parsed.value);
    const auto* conditional =
        root && root->statements.size() == 1
            ? as<corundum::ast::Conditional>(root->statements[0])
            : nullptr;
    const auto* outer = conditional
                            ? as<corundum::ast::BinaryExpr>(conditional->cond)
                            : nullptr;
    const auto* right =
        outer ? as<corundum::ast::BinaryExpr>(outer->right) : nullptr;
    const auto* left =
        outer ? as<corundum::ast::BinaryExpr>(outer->left) : nullptr;

    REQUIRE(outer);
    CHECK(outer->op == corundum::ast::BinOp::logical_or);
    REQUIRE(right);
    CHECK(right->op == corundum::ast::BinOp::logical_and);
    REQUIRE(left);
    CHECK(left->op == corundum::ast::BinOp::lt);
  }

  {
    // An assigned expression keeps the operators on its right; an assigned
    // array and an assignment in parentheses are one operand.
    using namespace corundum::ast;
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "a = b + c * d\n(a = b) + c\na = [b] + c\nx + y = z * 2\n");
    const auto* root = as<Block>(result.value);
    REQUIRE(root != nullptr && root->statements.size() == 4);
    const auto* assign = as<Assign>(root->statements[0]);
    const auto* value = assign ? as<BinaryExpr>(assign->value) : nullptr;
    CHECK(value && value->op == BinOp::add &&
          as<BinaryExpr>(value->right) != nullptr);
    for (const std::size_t i : {1, 2}) {
      const auto* sum = as<BinaryExpr>(root->statements[i]);
      CHECK(sum && sum->op == BinOp::add && as<Assign>(sum->left) != nullptr);
    }
    const auto* sum = as<BinaryExpr>(root->statements[3]);
    assign = sum ? as<Assign>(sum->right) : nullptr;
    value = assign ? as<BinaryExpr>(assign->value) : nullptr;
    CHECK(value && value->op == BinOp::mul);
  }

  {
    // An exponent may be negated; a negation takes the powers on its right.
    using namespace corundum::ast;
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "a ** not b ** c * d\nnot a ** b\n");
    const auto* root = as<Block>(result.value);
    REQUIRE(root != nullptr && root->statements.size() == 2);
    const auto* product = as<BinaryExpr>(root->statements[0]);
    const auto* power = product ? as<BinaryExpr>(product->left) : nullptr;
    REQUIRE(power != nullptr && power->op == BinOp::exp);
    const auto* negated = as<UnaryExpr>(power->right);
    const auto* exponent = negated ? as<BinaryExpr>(negated->operand) : nullptr;
    CHECK(exponent && exponent->op == BinOp::exp);
    negated = as<UnaryExpr>(root->statements[1]);
    CHECK(negated && as<BinaryExpr>(negated->operand) != nullptr);
  }

  {
    // A condition compares two values; a reserved word is never a name.
    using namespace corundum::ast;
    const auto& parser = *language.language.parser;
    const auto result = cursiv::test::expectCleanParse(
        parser, "while (nil_a + 1) == f(b) || c != 2\n  nil? 1\nend\n");
    const auto* root = as<Block>(result.value);
    REQUIRE(root != nullptr && root->statements.size() == 1);
    const auto* loop = as<While>(root->statements[0]);
    const auto* either = loop ? as<BinaryExpr>(loop->cond) : nullptr;
    REQUIRE(either != nullptr && either->op == BinOp::logical_or);
    const auto* equal = as<BinaryExpr>(either->left);
    CHECK(equal && equal->op == BinOp::eq &&
          as<BinaryExpr>(equal->left) != nullptr &&
          as<Call>(equal->right) != nullptr);
    for (const char* const source :
         {"if a\n  x = 1\nend\n", "if a == nil\n  x = 1\nend\n", "nil = 1\n",
          "x = 1\nend\n"})
      CHECK(!parser.parse(source, cursiv::kNoCancel).diagnostics.empty());
  }

  const auto sampleResult = cursiv::test::expectCleanParse(
      *language.language.parser, sample, "the sample");
  const auto* const model = as<corundum::ast::Block>(sampleResult.value);
  REQUIRE(model != nullptr);
  REQUIRE(!model->statements.empty());

  // Line 1 of the sample: `a = 1.1+2.5*2` -- read the assignment's shape and
  // the multiply's precedence back out, not merely that something parsed.
  const auto* const first = as<corundum::ast::Assign>(model->statements[0]);
  REQUIRE(first != nullptr);
  const auto* const target = as<corundum::ast::Ident>(first->target);
  REQUIRE(target != nullptr);
  CHECK(target->name == "a");
  const auto* const sum = as<corundum::ast::BinaryExpr>(first->value);
  REQUIRE(sum != nullptr);
  CHECK(sum->op == corundum::ast::BinOp::add);

  const auto fixtureResult = cursiv::test::expectCleanParse(
      *language.language.parser, fixture, "the fixture");
  const auto* const constructs = as<corundum::ast::Block>(fixtureResult.value);
  REQUIRE(constructs != nullptr);
  CHECK(constructs->statements.size() >= 20);

  const auto shop = cursiv::test::expectCleanParse(
      *language.language.parser,
      cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/shop.rb"));
  const auto* const program = as<corundum::ast::Block>(shop.value);
  REQUIRE(program != nullptr);
  CHECK(program->statements.size() == 75);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("corundum_grammar_test");
}
