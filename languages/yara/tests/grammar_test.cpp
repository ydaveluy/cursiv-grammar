#include <string>
#include <variant>
#include <vector>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "modern_cases.hpp"
#include "native_followup_cases.hpp"
#include "yara/CoreServices.hpp"
#include "yara/ast.hpp"

namespace {

auto rules(const yara::ast::Document* doc) {
  std::vector<const yara::ast::RuleDecl*> result;
  if (doc)
    for (const auto& declaration : doc->declarations)
      if (auto rule = std::get_if<yara::ast::RuleDecl*>(&declaration))
        result.push_back(*rule);
  return result;
}
}  // namespace

namespace {

// namespace
void the_examples_parse() {
  auto language = cursiv::createLanguage<yara::YaraCoreServices,
                                         yara::YaraSharedCoreServices,
                                         yara::install_core_module>();
  yara_followup::run(language);
  yara_audit::modern_cases(language);
  {
    auto repeated = cursiv::test::expectCleanParse(
        *language.language.parser,
        "private global private rule flags { condition: true }");
    const auto declarations = rules(repeated.valueAs<yara::ast::Document>());

    REQUIRE(declarations.size() == 1);
    REQUIRE(declarations[0]->isPrivate());
    REQUIRE(declarations[0]->isGlobal());
    REQUIRE(declarations[0]->modifiers.size() == 3);
    CHECK(declarations[0]->modifiers[2] == yara::ast::RuleModifier::isPrivate);
  }
  for (const char* path :
       {CURSIV_EXAMPLE_DIR "/ByteCode.MSIL.Backdoor.NjRAT.yar",
        CURSIV_EXAMPLE_DIR "/Linux.Backdoor.BPFDoor.yar"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }
  auto source = cursiv::test::readFile(CURSIV_SAMPLE);
  auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);

  auto doc = cursiv::ast_cast<yara::ast::Document>(result.value);
  auto declarations = rules(doc);
  unsigned imports = 0, includes = 0;
  if (doc)
    for (const auto& entry : doc->declarations) {
      imports += std::holds_alternative<yara::ast::ImportDecl*>(entry);
      includes += std::holds_alternative<yara::ast::IncludeDecl*>(entry);
    }
  REQUIRE(doc);
  REQUIRE(declarations.size() == 15);
  CHECK(imports == 2);
  CHECK(includes == 6);
  const yara::ast::RuleDecl* dummy = nullptr;
  const yara::ast::RuleDecl* rr = nullptr;
  for (auto rule : declarations) {
    if (rule->name == "_dummy3") dummy = rule;
    if (rule->name == "rr2") rr = rule;
  }
  REQUIRE(dummy);
  REQUIRE(dummy->isPrivate());
  REQUIRE(dummy->tags.size() == 2);
  CHECK(dummy->tags[0] == "Tag1");
  CHECK(dummy->tags[1] == "Tag2");
  REQUIRE(dummy->meta.size() == 5);
  auto one = std::get_if<std::string>(&dummy->meta[0]->value);
  auto hex = std::get_if<yara::ast::IntegerLiteral*>(&dummy->meta[2]->value);
  auto boolean = std::get_if<bool>(&dummy->meta[4]->value);
  REQUIRE(one);
  CHECK(*one == "a");
  REQUIRE(hex);
  REQUIRE(*hex);
  CHECK(yara::integerValue((*hex)->text) == 0);
  REQUIRE(boolean);
  REQUIRE(!*boolean);
  auto of = rr ? cursiv::ast_cast<yara::ast::OfExpr>(rr->condition) : nullptr;
  REQUIRE(of);
  REQUIRE(of->set.size() == 1);
  auto pattern = cursiv::ast_cast<yara::ast::Literal>(of->set[0]);
  REQUIRE(pattern);
  CHECK(pattern->text == "rr*");
  auto coverage = cursiv::test::readFile(CURSIV_TEST_DIR "/coverage.yar");
  auto covered =
      cursiv::test::expectCleanParse(*language.language.parser, coverage);

  auto coverageRules =
      rules(cursiv::ast_cast<yara::ast::Document>(covered.value));
  REQUIRE(coverageRules.size() == 1);
  REQUIRE(coverageRules[0]->strings.size() == 2);
  auto regex =
      std::get_if<yara::ast::RegexLit*>(&coverageRules[0]->strings[0]->value);
  REQUIRE(regex);
  REQUIRE(*regex);
  CHECK((*regex)->text == "/abc[0-9]+/i");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("yara_grammar_test");
}
