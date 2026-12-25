// The smoke test of the language: parse every file in example/, and check each
// tree; functions.fol under tests/ is also read back field by field.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "fol/CoreServices.hpp"
#include "fol/ast.hpp"
#include "native_cases.hpp"

namespace {

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<fol::FolCoreServices, fol::FolSharedCoreServices,
                             fol::install_core_module>();

  audit_regressions::run(language.language, *language.shared);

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

    const auto* const root = result.valueAs<fol::ast::Condition>();
    CHECK(root != nullptr);
  }

  REQUIRE(total != 0);

  const std::filesystem::path funcPath =
      std::filesystem::path(CURSIV_TEST_DIR) / "functions.fol";

  const std::string funcText = cursiv::test::readFile(funcPath.string());
  CHECK(!funcText.empty());
  const cursiv::ParseResult funcResult = cursiv::test::expectCleanParse(
      *language.language.parser, funcText, funcPath.filename().string());

  fol::ast::Condition* const cond = as<fol::ast::Condition>(funcResult.value);
  REQUIRE(cond != nullptr);
  REQUIRE(cond->formulas.size() == 4);
  fol::ast::EqualityAtom* const eq =
      as<fol::ast::EqualityAtom>(cond->formulas[0]);
  fol::ast::FuncCall* const call =
      eq != nullptr ? as<fol::ast::FuncCall>(eq->left) : nullptr;
  REQUIRE(call != nullptr);
  CHECK(call->func == "presidentOf");
  CHECK(call->args.size() == 1);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("fol_grammar_test");
}
