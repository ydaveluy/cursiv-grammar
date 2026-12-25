#include "audit_regressions.hpp"
#include "code_audit.hpp"
#include "native_followup.hpp"
// The smoke test of the language: parse every file under example/, the way
// a workspace would, and read a few real field values back out of one of
// them so a converter that silently misreads a value does not pass.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "solidity/CoreServices.hpp"
#include "solidity/ast.hpp"

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry : fs::directory_iterator(dir))
      if (entry.path().extension() == ".sol") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<solidity::SolidityCoreServices,
                             solidity::SoliditySharedCoreServices,
                             solidity::install_core_module>();
  for (const auto source : {"pragma solidity /* ; */ ^0.8.20; contract C {}",
                            "pragma solidity ^0.8.20 // ;\n; contract C {}"}) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* unit = parsed.valueAs<solidity::ast::SourceUnit>();

    REQUIRE(unit);
    REQUIRE(unit->items.size() == 2);
    const auto* pragma =
        cursiv::ast_cast<solidity::ast::PragmaDirective>(unit->items[0]);
    REQUIRE(pragma);
    REQUIRE(pragma->text.find(';') != std::string_view::npos);
    CHECK(cursiv::ast_cast<solidity::ast::ContractDefinition>(unit->items[1]));
  }
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    REQUIRE(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<solidity::ast::SourceUnit>();
    CHECK(root != nullptr);
  }

  // small_test.sol names one contract, one external function taking one
  // `address` parameter: read those fields back rather than trust the
  // structural check alone.
  const std::string small = cursiv::test::readFile(
      (fs::path(CURSIV_EXAMPLE_DIR) / "small_test.sol").string());
  const cursiv::ParseResult result =
      language.language.parser->parse(small, cursiv::kNoCancel);
  const auto& unit =
      *static_cast<const solidity::ast::SourceUnit*>(result.value);

  const solidity::ast::ContractDefinition* contract = nullptr;
  for (const solidity::ast::Item* const item : unit.items)
    if (item != nullptr &&
        item->type == &cursiv::kAstTypeTag<solidity::ast::ContractDefinition>) {
      contract = static_cast<const solidity::ast::ContractDefinition*>(item);
      break;
    }
  REQUIRE(contract != nullptr);
  CHECK(contract->name == "Ballot");

  const solidity::ast::FunctionDefinition* function = nullptr;
  for (const solidity::ast::Item* const item : contract->body)
    if (item != nullptr &&
        item->type == &cursiv::kAstTypeTag<solidity::ast::FunctionDefinition>) {
      function = static_cast<const solidity::ast::FunctionDefinition*>(item);
      break;
    }
  REQUIRE(function != nullptr);
  CHECK(function->name == "x");
  REQUIRE(function->parameters.size() == 1);
  REQUIRE(function->parameters[0] != nullptr);
  CHECK(function->parameters[0]->name == "to");
  const solidity::ast::TypeName* const paramType =
      function->parameters[0]->type;
  REQUIRE(paramType != nullptr);
  REQUIRE(paramType->type ==
          &cursiv::kAstTypeTag<solidity::ast::ElementaryType>);
  const auto& elementary =
      *static_cast<const solidity::ast::ElementaryType*>(paramType);
  CHECK(elementary.text == "address");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_followup::run();
  audit_regressions::run();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("solidity_grammar_test");
}
