

#include "bandwidth_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_followup.hpp"
#include "pf/CoreServices.hpp"
#include "pf/ast.hpp"
// The smoke test of the language: every corpus document parses clean, the
// constructs the corpus never exercises parse from documents of our own,
// and one document is read back field by field.

#include <string>

namespace {

const char* const kExamples[] = {
    "example1.pf", "example2.pf",  "example3.pf",  "example4.pf",
    "example5.pf", "example6.pf",  "example7.pf",  "example8.pf",
    "example9.pf", "example10.pf", "example11.pf",
};

const char* const kFeatures[] = {
    "options.pf",
    "filteropts.pf",
    "tables_queues_anchors.pf",
};

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<pf::PfCoreServices, pf::PfSharedCoreServices,
                             pf::install_core_module>();
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "pass from ::1 to any");
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<pf::PfCoreServices, pf::PfSharedCoreServices,
                             pf::install_core_module>();
  pf_followup::run(language.language);
  bandwidth_cases::run(language.language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<pf::ast::File>();
    REQUIRE(root != nullptr);

    const auto& file = *root;
    CHECK(!file.lines.empty());
  }

  for (const char* const name : kFeatures) {
    const std::string path = std::string(CURSIV_TEST_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<pf::ast::File>();
    CHECK(root != nullptr);
  }

  // The name of an anchor or of a route, bare or in quotes.
  {
    const auto named = cursiv::test::expectCleanParse(
        *language.language.parser,
        "anchor \"a b\" {\nanchor c in\n}\nanchor\nd = \"e\"\n"
        "pass from route \"f\" to route g\n");
    const auto* const root = named.valueAs<pf::ast::File>();
    REQUIRE(root != nullptr);
    std::string names;
    for (const auto* node : named.nodes()) {
      if (const auto* anchor = cursiv::ast_cast<pf::ast::AnchorRule>(node))
        names += "anchor <" + std::string(anchor->name) + "> ";
      if (const auto* from = cursiv::ast_cast<pf::ast::FromSpec>(node))
        names += "from <" + std::string(from->routeName) + "> ";
      if (const auto* to = cursiv::ast_cast<pf::ast::ToSpec>(node))
        names += "to <" + std::string(to->routeName) + "> ";
    }
    CHECK(root->lines.size() == 6);
    CHECK(names == "anchor <a b> anchor <c> anchor <> from <f> to <g> ");
  }

  // example1.pf, read back field by field.
  const std::string text =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/example1.pf");
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& file = *static_cast<const pf::ast::File*>(result.value);
  REQUIRE(file.lines.size() == 3);

  const auto* const* const varPtr = std::get_if<pf::ast::Var*>(&file.lines[0]);
  REQUIRE(varPtr != nullptr);
  REQUIRE(*varPtr != nullptr);
  CHECK((*varPtr)->name == "$ext_if");
  CHECK((*varPtr)->value == "kue0");

  const auto* const* const rulePtr =
      std::get_if<pf::ast::Rule*>(&file.lines[1]);
  REQUIRE(rulePtr != nullptr);
  REQUIRE(*rulePtr != nullptr);
  const pf::ast::Rule& scrubRule = **rulePtr;
  CHECK(scrubRule.action == "match");
  REQUIRE(scrubRule.hosts != nullptr);
  REQUIRE(scrubRule.hosts->all);
  REQUIRE(scrubRule.filterOpts.size() == 1);
  CHECK(scrubRule.filterOpts[0]->kind == "scrub");
  REQUIRE(scrubRule.filterOpts[0]->scrubOpts.size() == 2);

  const auto* const* const blockPtr =
      std::get_if<pf::ast::Rule*>(&file.lines[2]);
  REQUIRE(blockPtr != nullptr);
  REQUIRE(*blockPtr != nullptr);
  const pf::ast::Rule& blockRule = **blockPtr;
  CHECK(blockRule.action == "block");
  CHECK(blockRule.blockReturn == "return");
  REQUIRE(blockRule.log());
  REQUIRE(blockRule.onIf != nullptr);
  REQUIRE(blockRule.onIf->ifaces.size() == 1);
  REQUIRE(blockRule.onIf->ifaces[0]->macro != nullptr);
  CHECK(blockRule.onIf->ifaces[0]->macro->macro.refText == "$ext_if");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("pf_grammar_test");
}
