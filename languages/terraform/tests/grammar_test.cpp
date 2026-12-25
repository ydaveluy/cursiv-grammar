#include "audit_regressions.hpp"
#include "code_audit.hpp"
// The grammar end to end: every document under `example/`, subdirectories
// included, parses clean -- no recovery, no diagnostics -- and builds a File
// at the root.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "expression_layout_cases.hpp"
#include "native_followup_cases.hpp"
#include "terraform/CoreServices.hpp"
#include "terraform/ast.hpp"

namespace {

namespace fs = std::filesystem;

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<terraform::TerraformCoreServices,
                             terraform::TerraformSharedCoreServices,
                             terraform::install_core_module>();
  terraform_native_followup::run(language);
  terraform_expression_layout::run(language);

  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".tf")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<terraform::ast::File>();
      CHECK(root != nullptr);
    }
  }

  REQUIRE(count != 0);

  // Unary operators bind tighter than every infix level (HCL native syntax
  // spec, "Operator Precedence"): -var.a * 2 is (-var.a) * 2.
  {
    const cursiv::ParseResult r = cursiv::test::expectCleanParse(
        *language.language.parser, "locals {\n  x = -var.a * 2\n}\n");

    const auto* file = as<terraform::ast::File>(r.value);
    const auto* locals = file != nullptr && !file->items.empty()
                             ? as<terraform::ast::Block>(file->items[0])
                             : nullptr;
    const auto* arg = locals != nullptr && !locals->body.empty()
                          ? as<terraform::ast::Argument>(locals->body[0])
                          : nullptr;
    const auto* mul =
        arg != nullptr ? as<terraform::ast::BinaryExpr>(arg->value) : nullptr;
    const auto* neg =
        mul != nullptr ? as<terraform::ast::UnaryExpr>(mul->left) : nullptr;
    REQUIRE(mul != nullptr);
    CHECK(mul->op == terraform::ast::Operator::multiply);
    REQUIRE(neg != nullptr);
    CHECK(neg->op == terraform::ast::UnaryOp::negate);
    CHECK(as<terraform::ast::MemberExpr>(neg->operand) != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("terraform_grammar_test");
}
