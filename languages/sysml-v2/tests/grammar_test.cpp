#include "audit_regressions.hpp"
#include "native_followup_cases.hpp"
// sysmlv2 end to end: every corpus document (the three shipped examples)
// parses clean, and so does every document this port added to exercise a
// construct the corpus does not reach. One document's field values are read
// back, so a converter that silently drops a value would fail here even
// though the structural checks above it would not notice.

#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "sysmlv2/CoreServices.hpp"
#include "sysmlv2/ast.hpp"

namespace {

namespace ast = sysmlv2::ast;

// Every document read into one place and kept alive for the run: every
// `string_view` in a tree points into the source that built it.
struct Doc {
  const char* dir;
  const char* name;
  bool isCorpus;  // one of the three shipped examples, counted in results
  std::string text;
  cursiv::ParseResult result;
};

const ast::Element* find(const std::vector<ast::Element*>& members,
                         std::string_view name) {
  for (ast::Element* const m : members)
    if (m != nullptr && m->name == name) return m;
  return nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<sysmlv2::SysmlV2CoreServices,
                             sysmlv2::SysmlV2SharedCoreServices,
                             sysmlv2::install_core_module>();
  native_followup::run(language.language);

  std::vector<Doc> docs;
  docs.push_back({CURSIV_EXAMPLE_DIR, "camera.sysml", true, {}, {}});
  docs.push_back({CURSIV_EXAMPLE_DIR, "toaster-system.sysml", true, {}, {}});
  docs.push_back({CURSIV_EXAMPLE_DIR, "vehicle-model.sysml", true, {}, {}});
  docs.push_back({CURSIV_TEST_DIR, "library.sysml", false, {}, {}});
  docs.push_back({CURSIV_TEST_DIR, "expressions.sysml", false, {}, {}});
  docs.push_back({CURSIV_TEST_DIR, "behavior.sysml", false, {}, {}});

  for (Doc& d : docs) {
    d.text = cursiv::test::readFile(std::string(d.dir) + "/" + d.name);
    CHECK(!d.text.empty());
    d.result = cursiv::test::expectCleanParse(*language.language.parser, d.text,
                                              d.name);
  }

  std::size_t corpusTotal = 0;
  for (const Doc& d : docs) {
    CHECK(d.result.valueAs<ast::RootNamespace>() != nullptr);
    if (d.isCorpus) ++corpusTotal;
  }
  CHECK(corpusTotal == 3);

  // Read real field values back out of toaster-system.sysml's tree: a
  // converter that silently yields the wrong value, or a converter that
  // refuses, would not fail any check above -- diagnostics is where it
  // shows, and this walk is where a wrong value shows.
  const ast::RootNamespace* root = docs[1].result.valueAs<ast::RootNamespace>();
  CHECK(root != nullptr);
  if (root != nullptr) {
    const ast::Element* pkg = find(root->members, "ToasterSystem");
    CHECK(pkg != nullptr && pkg->kind == "package");
    if (pkg != nullptr) {
      const ast::Element* toaster = find(pkg->members, "Toaster");
      CHECK(toaster != nullptr && toaster->kind == "part" && toaster->isDef);
      if (toaster != nullptr) {
        const ast::Element* heating = find(toaster->members, "heatingElements");
        CHECK(heating != nullptr && heating->multiplicity == "[2]");
        CHECK(heating != nullptr && !heating->specs.empty() &&
              heating->specs[0]->kind == ":" &&
              heating->specs[0]->target == "HeatingElement");

        const ast::Element* voltage = find(toaster->members, "voltage");
        CHECK(voltage != nullptr && voltage->value != nullptr);
        if (voltage != nullptr && voltage->value != nullptr) {
          const auto* lit = static_cast<const ast::Literal*>(voltage->value);
          CHECK(voltage->value->type == &cursiv::kAstTypeTag<ast::Literal>);
          CHECK(lit->text == "120.0");
        }

        const ast::Element* slots = find(toaster->members, "slots");
        CHECK(slots != nullptr && slots->value != nullptr);
        if (slots != nullptr && slots->value != nullptr) {
          const auto* lit = static_cast<const ast::Literal*>(slots->value);
          CHECK(lit->text == "2");
        }
      }

      const ast::Element* myToaster = find(pkg->members, "myToaster");
      CHECK(myToaster != nullptr && myToaster->kind == "part" &&
            !myToaster->specs.empty() &&
            myToaster->specs[0]->target == "Toaster");
      if (myToaster != nullptr) {
        // `:>> maxTemp = 230.0;` names no identification of its own --
        // `maxTemp` is the redefinition's target, so it lives in `specs`,
        // not in `name`.
        const ast::Element* redef = nullptr;
        for (ast::Element* const m : myToaster->members) {
          if (m != nullptr && !m->specs.empty() &&
              m->specs[0]->target == "maxTemp")
            redef = m;
        }
        CHECK(redef != nullptr && redef->specs[0]->kind == ":>>");
        CHECK(redef != nullptr && redef->value != nullptr &&
              static_cast<const ast::Literal*>(redef->value)->text == "230.0");
      }
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("sysmlv2_grammar_test");
}
