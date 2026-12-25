// The grammar's smoke test: the upstream corpus and this port's own
// coverage document both parse clean, a few real field values read back,
// and a malformed invariant carries a diagnostic.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_regressions.hpp"
#include "ocl/CoreServices.hpp"
#include "ocl/ast.hpp"
#include "tuple_cases.hpp"

namespace {

namespace ast = ocl::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ocl::OclCoreServices, ocl::OclSharedCoreServices,
                             ocl::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
  ocl_tuple_cases::run(language.language);
  ocl_native_regressions(parser);

  // contextExamples.ocl: the upstream corpus, 30 context specifications.
  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* model = as<ast::Model>(result.value);
    REQUIRE(model != nullptr);
    REQUIRE(model->specs.size() == 30);

    const auto* first = as<ast::Invariant>(model->specs[0]);
    REQUIRE(first != nullptr);
    CHECK(first->contextName == "ProductionOrder");
    CHECK(first->name.empty());
    const auto* exists = as<ast::Call>(first->body);
    REQUIRE(exists != nullptr);
    REQUIRE(exists->arrow);
    CHECK(exists->name == "exists");

    const auto* derived = as<ast::DerivedAttribute>(model->specs[4]);
    REQUIRE(derived != nullptr);
    CHECK(derived->qualifiedName == "MyClass::derivedAttribute");
    const auto* namedType = as<ast::NamedType>(derived->type);
    REQUIRE(namedType != nullptr);
    CHECK(namedType->name == "Integer");
    REQUIRE(derived->init == nullptr);
    const auto* sum = as<ast::BinaryExpr>(derived->derive);
    REQUIRE(sum != nullptr);
    CHECK(sum->op == "+");
  }

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/library-model.ocl";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }

  // constructs.ocl: this port's own corpus -- one of each construct not
  // reached by the upstream examples.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/constructs.ocl");
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* model = as<ast::Model>(result.value);
    REQUIRE(model != nullptr);

    const auto* named = as<ast::Invariant>(model->specs[0]);
    REQUIRE(named != nullptr);
    CHECK(named->name == "named");
    CHECK(named->contextName == "Sample");

    const auto* wheel = as<ast::DerivedAttribute>(model->specs[1]);
    REQUIRE(wheel != nullptr);
    const auto* zero = as<ast::IntLit>(wheel->init);
    REQUIRE(zero != nullptr);
    CHECK(zero->value == 0);

    // OrderedSet{1, 2, 3}->union(Bag{4, 5})->size() = 3 -- the collection
    // kind lost its trailing brace, and the union's argument is its own
    // collection literal.
    const auto* warehouseUnion = as<ast::Invariant>(model->specs[8]);
    REQUIRE(warehouseUnion != nullptr);
    const auto* sizeEq = as<ast::BinaryExpr>(warehouseUnion->body);
    const auto* sizeCall =
        sizeEq != nullptr ? as<ast::Call>(sizeEq->left) : nullptr;
    const auto* unionCall =
        sizeCall != nullptr ? as<ast::Call>(sizeCall->object) : nullptr;
    const auto* orderedSet =
        unionCall != nullptr ? as<ast::SetLiteral>(unionCall->object) : nullptr;
    REQUIRE(orderedSet != nullptr);
    CHECK(orderedSet->kind == "OrderedSet");
    REQUIRE(orderedSet->items.size() == 3);
    REQUIRE(unionCall->args.size() == 1);
    const auto* bag = as<ast::SetLiteral>(unionCall->args[0]);
    REQUIRE(bag != nullptr);
    CHECK(bag->kind == "Bag");
    REQUIRE(bag->items.size() == 2);

    // 1.5 <> null and "double quoted \n escape" <> '' -- the outer 'and'
    // splits into two '<>' comparisons; the second's left operand is the
    // escaped string.
    const auto* literals = as<ast::Invariant>(model->specs[16]);
    const auto* bothChecks =
        literals != nullptr ? as<ast::BinaryExpr>(literals->body) : nullptr;
    const auto* stringsEq = bothChecks != nullptr
                                ? as<ast::BinaryExpr>(bothChecks->right)
                                : nullptr;
    const auto* escaped =
        stringsEq != nullptr ? as<ast::StringLit>(stringsEq->left) : nullptr;
    REQUIRE(escaped != nullptr);
    REQUIRE(escaped->value.find('\n') != std::string_view::npos);

    // (x mod 2) = 0 and ... and x <: y -- five 'and'-level terms, so the
    // outermost node is the last 'and', over the rightmost comparison.
    const auto* ops = as<ast::Invariant>(model->specs.back());
    const auto* top = as<ast::BinaryExpr>(ops->body);
    REQUIRE(top != nullptr);
    CHECK(top->op == "and");
    const auto* rightmost = as<ast::BinaryExpr>(top->right);
    REQUIRE(rightmost != nullptr);
    CHECK(rightmost->op == "<:");
  }

  // Precedence, OMG OCL 2.4 section 7.4.8: relational binds tighter than
  // equality, and `and`/`or`/`xor`/`implies` are four levels, not one.
  {
    const std::string text = "context D inv: true = 1 < 2";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* model = as<ast::Model>(result.value);
    const auto* inv =
        model != nullptr ? as<ast::Invariant>(model->specs[0]) : nullptr;
    const auto* eq = inv != nullptr ? as<ast::BinaryExpr>(inv->body) : nullptr;
    REQUIRE(eq != nullptr);
    CHECK(eq->op == "=");
    const auto* cmp = as<ast::BinaryExpr>(eq->right);
    REQUIRE(cmp != nullptr);
    CHECK(cmp->op == "<");
  }
  {
    const std::string text = "context D inv: 1 = 1 or 2 = 2 and 3 = 3";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* model = as<ast::Model>(result.value);
    const auto* inv =
        model != nullptr ? as<ast::Invariant>(model->specs[0]) : nullptr;
    const auto* orExpr =
        inv != nullptr ? as<ast::BinaryExpr>(inv->body) : nullptr;
    REQUIRE(orExpr != nullptr);
    CHECK(orExpr->op == "or");
    const auto* andExpr = as<ast::BinaryExpr>(orExpr->right);
    REQUIRE(andExpr != nullptr);
    CHECK(andExpr->op == "and");
  }

  // invalid.ocl: `context ID inv` with no ':' must carry a diagnostic.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/invalid.ocl");
    const cursiv::ParseResult result = parser.parse(text, cursiv::kNoCancel);
    CHECK(!result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ocl_grammar_test");
}
