#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every file of example/, and check each tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "propcalc/CoreServices.hpp"
#include "propcalc/ast.hpp"

namespace {

namespace fs = std::filesystem;

void checkFile(
    const cursiv::CoreLanguage<propcalc::PropcalcCoreServices,
                               propcalc::PropcalcSharedCoreServices>& language,
    const fs::path& path) {
  const std::string text = cursiv::test::readFile(path.string());
  CHECK(!text.empty());

  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  const auto* const root = result.valueAs<propcalc::ast::Proposition>();
  CHECK(root != nullptr);
}

bool isEmptyVariable(const propcalc::ast::Expr* const expr) {
  return expr != nullptr &&
         expr->type == &cursiv::kAstTypeTag<propcalc::ast::VariableRef> &&
         static_cast<const propcalc::ast::VariableRef*>(expr)->name.empty();
}

// An operand left out is an empty variable, never a null.
template <class Language>
void checkEmptyOperands(const Language& language) {
  using propcalc::ast::Proposition;
  const cursiv::Parser& parser = *language.language.parser;

  const cursiv::ParseResult bare = cursiv::test::expectCleanParse(parser, "|-");
  const Proposition* const sequent = bare.valueAs<Proposition>();

  REQUIRE(sequent != nullptr);
  REQUIRE(sequent->premises != nullptr);
  REQUIRE(sequent->conclusion != nullptr);
  REQUIRE(isEmptyVariable(sequent->premises));
  REQUIRE(isEmptyVariable(sequent->conclusion));

  const cursiv::ParseResult negated =
      cursiv::test::expectCleanParse(parser, "! |- p");
  const Proposition* const negation = negated.valueAs<Proposition>();
  const auto* const not_ = negation == nullptr ? nullptr : negation->premises;

  REQUIRE(not_ != nullptr);
  REQUIRE(not_->type == &cursiv::kAstTypeTag<propcalc::ast::Negation>);
  REQUIRE(isEmptyVariable(
      static_cast<const propcalc::ast::Negation*>(not_)->operand));

  const cursiv::ParseResult chain =
      cursiv::test::expectCleanParse(parser, "p ^ |- q");
  const Proposition* const open = chain.valueAs<Proposition>();
  const auto* binary =
      open ? cursiv::ast_cast<propcalc::ast::Binary>(open->premises) : nullptr;

  REQUIRE(binary);
  CHECK(binary->op == propcalc::ast::Connective::conjunction);
  CHECK(isEmptyVariable(binary->right));
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<propcalc::PropcalcCoreServices,
                             propcalc::PropcalcSharedCoreServices,
                             propcalc::install_core_module>();

  std::vector<fs::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry : fs::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".propcalc")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  checkEmptyOperands(language);
  for (const fs::path& path : files) checkFile(language, path);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("propcalc_grammar_test");
}
