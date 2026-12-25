#include "audit_regressions.hpp"
#include "modern_cases.hpp"
#include "native_followup.hpp"
// The smoke test of the language: parse every document under example/ and
// check the tree is clean -- no repair, no diagnostic, the right root.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "vhdl/CoreServices.hpp"
#include "vhdl/ast.hpp"

namespace {

const char* const kExamples[] = {
    "add_pkg.vhd",          "generic_mux.vhd",
    "literals.vhd",         "misc.vhd",
    "numeric_bit-body.vhd", "numeric_bit.vhd",
    "numeric_std.vhd",      "signed.vhd",
    "standard.vhd",         "std_logic_1164_body.vhd",
    "std_logic_1164.vhd",   "std_logic_textio.vhd",
    "test_generate.vhd",    "test_pkg.vhd",
    "textio.vhd",           "unsigned.vhd",
};

// coverage.vhd is this port's own document, not the upstream corpus.
const char* const kTestFiles[] = {
    "coverage.vhd",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<vhdl::VhdlCoreServices,
                                               vhdl::VhdlSharedCoreServices,
                                               vhdl::install_core_module>();
  vhdl_audit::modern_cases(language);
  vhdl_native_followup::run(language);

  auto checkSample = [&](const std::string& path) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<vhdl::ast::DesignFile>();
    CHECK(root != nullptr);
  };

  for (const char* const name : kExamples)
    checkSample(std::string(CURSIV_EXAMPLE_DIR) + "/" + name);
  for (const char* const name : kTestFiles)
    checkSample(std::string(CURSIV_TEST_DIR) + "/" + name);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("vhdl_grammar_test");
}
