#include "audit_regressions.hpp"
#include "directive_cases.hpp"
#include "precision_cases.hpp"
// SHARC end to end: upstream ships no corpus, so this port's own documents
// live under tests/. Checks acceptance, a clean diagnostics list, and a few AST fields read back from a declaration.

#include <memory>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "sharc/CoreServices.hpp"
#include "sharc/ast.hpp"
#include "sharc/generated/Sharc/Module.hpp"

namespace {

namespace ast = sharc::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      sharc::generated::Sharc::createParser();
  return *p;
}

void document(const char* name) {
  const std::string path = std::string(CURSIV_TEST_DIR) + "/" + name;
  const std::string text = cursiv::test::readFile(path);
  CHECK(!text.empty());
  cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), text, name);
  const auto* const root = r.valueAs<ast::Program>();
  CHECK(root != nullptr);
}

void declarations_field_values() {
  const std::string text =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/values.dsp");
  cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), text, "values.dsp readback");
  auto* const program = r.valueAs<ast::Program>();
  REQUIRE(program != nullptr && program->statements.size() == 2);

  const auto* const first =
      cursiv::ast_cast<ast::Declaration>(program->statements[0]->atom);
  CHECK(first != nullptr);
  if (first != nullptr) {
    CHECK(first->names.size() == 1 && first->names[0] == "offset");
    CHECK(first->values.size() == 1);
    if (first->values.size() == 1) {
      const auto* const num =
          cursiv::ast_cast<ast::NumberLit>(first->values[0]);
      CHECK(num != nullptr && num->value == "42");
    }
  }

  const auto* const second =
      cursiv::ast_cast<ast::Declaration>(program->statements[1]->atom);
  CHECK(second != nullptr);
  if (second != nullptr) {
    CHECK(second->is_array);
    CHECK(second->size != nullptr);
    if (second->size != nullptr) {
      const auto* const size = cursiv::ast_cast<ast::NumberLit>(second->size);
      CHECK(size != nullptr && size->value == "3");
    }
    CHECK(second->values.size() == 3);
    if (second->values.size() == 3) {
      for (std::size_t i = 0; i < 3; ++i) {
        const auto* const v =
            cursiv::ast_cast<ast::NumberLit>(second->values[i]);
        CHECK(v != nullptr);
      }
    }
  }
}

void refused_texts() {
  CHECK(!engine().parse("", cursiv::kNoCancel).accepted ||
        engine().parse("", cursiv::kNoCancel).cst().recovered());
  cursiv::ParseResult r = engine().parse("r0 = ;\n", cursiv::kNoCancel);
  CHECK(r.cst().recovered() || !r.diagnostics.empty());
}

void example_document() {
  const std::string text =
      cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/audio_filters.dsp");
  CHECK(!text.empty());
  cursiv::test::expectCleanParse(engine(), text, "audio_filters.dsp");
}

void the_sample_parses() {
  sharc_directive_cases::run(engine());
  const auto language = cursiv::createLanguage<sharc::SharcCoreServices,
                                               sharc::SharcSharedCoreServices,
                                               sharc::install_core_module>();
  sharc_precision_cases::run(language.language);
  document("declarations.dsp");
  document("directives.dsp");
  document("sections.dsp");
  document("instructions.dsp");
  example_document();
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_sample_parses();
  declarations_field_values();
  refused_texts();
  return cursiv::test::report("sharc_grammar_test");
}
