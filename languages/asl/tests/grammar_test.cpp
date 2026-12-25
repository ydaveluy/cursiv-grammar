// The smoke test of the language: parse every document under `example/`,
// require a clean parse, and read a few real field values back out of one
// of them so a converter that silently yields the wrong value is caught.

#include <filesystem>
#include <string>
#include <vector>

#include "asl/CoreServices.hpp"
#include "asl/ast.hpp"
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
  const auto language =
      cursiv::createLanguage<asl::AslCoreServices, asl::AslSharedCoreServices,
                             asl::install_core_module>();

  const std::filesystem::path example_dir = CURSIV_EXAMPLE_DIR;
  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".asl")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  for (const auto& path : files) {
    // Both the text and the ParseResult must outlive every read of the
    // tree: its string_views point into the text, and its nodes live in
    // the arena the ParseResult owns.
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* model = as<asl::ast::Model>(result.value);
    REQUIRE(model != nullptr);
    CHECK(!model->statements.empty());
  }

  // Re-parsed on its own, kept alive for the rest of main: a converter that
  // silently yields the wrong value passes every check above.
  const std::string assignments_text =
      cursiv::test::readFile((example_dir / "assignments.asl").string());
  const cursiv::ParseResult assignments_result =
      language.language.parser->parse(assignments_text, cursiv::kNoCancel);
  const auto* assignments_model = as<asl::ast::Model>(assignments_result.value);
  REQUIRE(assignments_model != nullptr);

  // Read a few real values back: a converter that silently yields the
  // wrong value passes every structural check above.
  const auto& stmts = assignments_model->statements;
  REQUIRE(stmts.size() == 24);

  const auto* a0 = as<asl::ast::Assignment>(stmts[0]);
  REQUIRE(a0 != nullptr);
  const auto* a0_target = as<asl::ast::VariableRef>(a0->target);
  REQUIRE(a0_target != nullptr);
  CHECK(a0_target->name == "variable1");
  const auto* a0_value = as<asl::ast::IntegerConstant>(a0->value);
  REQUIRE(a0_value != nullptr);
  CHECK(a0_value->value == 5);

  const auto* a4 = as<asl::ast::Assignment>(stmts[4]);
  const auto* a4_value =
      a4 != nullptr ? as<asl::ast::IntegerConstant>(a4->value) : nullptr;
  REQUIRE(a4_value != nullptr);
  CHECK(a4_value->value == -100);

  const auto* a6 = as<asl::ast::Assignment>(stmts[6]);
  const auto* a6_target =
      a6 != nullptr ? as<asl::ast::ObjectAttribute>(a6->target) : nullptr;
  const auto* a6_value =
      a6 != nullptr ? as<asl::ast::RealConstant>(a6->value) : nullptr;
  REQUIRE(a6_target != nullptr);
  CHECK(a6_target->base == "variable4");
  CHECK(a6_target->attribute == "Real_attribute");
  REQUIRE(a6_value != nullptr);
  REQUIRE(a6_value->value >= 1.229);
  REQUIRE(a6_value->value <= 1.231);

  const auto* a7 = as<asl::ast::Assignment>(stmts[7]);
  const auto* a7_value =
      a7 != nullptr ? as<asl::ast::BooleanConstant>(a7->value) : nullptr;
  REQUIRE(a7_value != nullptr);
  CHECK(a7_value->value == true);

  const auto* a14 = as<asl::ast::Assignment>(stmts[14]);
  const auto* a14_value =
      a14 != nullptr ? as<asl::ast::TextConstant>(a14->value) : nullptr;
  REQUIRE(a14_value != nullptr);
  CHECK(a14_value->value == "Hello");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("asl_grammar_test");
}
