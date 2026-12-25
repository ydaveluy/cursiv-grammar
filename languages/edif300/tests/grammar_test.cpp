// The smoke test of the language: the upstream corpus document (empty.edf)
// parses clean and its header/library/design structure reads back correctly;
// coverage.edf (ours, not upstream) exercises constructs empty.edf does not
// reach: keyword levels, boolean expressions, numbers, nested comments,
// nets, instances, properties, a deliberately invalid document.

#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "edif300/CoreServices.hpp"
#include "edif300/ast.hpp"

namespace {

namespace ast = edif300::ast;

const ast::Form* as_form(const ast::Value& v) {
  if (!std::holds_alternative<cursiv::AstNode*>(v)) return nullptr;
  const cursiv::AstNode* node = std::get<cursiv::AstNode*>(v);
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<ast::Form>)
    return nullptr;
  return static_cast<const ast::Form*>(node);
}

// Depth-first search for the first Form (anywhere below, args included)
// whose keyword matches -- good enough for a smoke test's navigation.
const ast::Form* find(const ast::Form* root, std::string_view keyword) {
  if (root == nullptr) return nullptr;
  for (const ast::Value& v : root->args) {
    const ast::Form* child = as_form(v);
    if (child == nullptr) continue;
    if (child->keyword == keyword) return child;
    if (const ast::Form* deep = find(child, keyword); deep != nullptr)
      return deep;
  }
  return nullptr;
}

std::string_view as_text(const ast::Value& v) {
  return std::holds_alternative<std::string_view>(v)
             ? std::get<std::string_view>(v)
             : std::string_view{};
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<edif300::Edif300CoreServices,
                             edif300::Edif300SharedCoreServices,
                             edif300::install_core_module>();

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/registered_adder.edf";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // -- the upstream corpus: empty.edf --
  const std::string corpusPath = std::string(CURSIV_EXAMPLE_DIR) + "/empty.edf";
  const std::string corpusText = cursiv::test::readFile(corpusPath);
  REQUIRE(!corpusText.empty());

  const cursiv::ParseResult corpus = cursiv::test::expectCleanParse(
      *language.language.parser, corpusText, corpusPath);

  const auto* const corpusRoot = corpus.valueAs<ast::Form>();
  REQUIRE(corpusRoot != nullptr);
  const auto& root = *corpusRoot;
  CHECK(root.keyword == "(edif");
  REQUIRE(!root.args.empty());
  CHECK(as_text(root.args[0]) == "EXAMPLE_EMPTY");

  const ast::Form* library = find(&root, "(library");
  REQUIRE(library != nullptr);
  REQUIRE(!library->args.empty());
  CHECK(as_text(library->args[0]) == "LIB");
  const ast::Form* cell = find(library, "(cell");
  REQUIRE(cell != nullptr);
  REQUIRE(!cell->args.empty());
  CHECK(as_text(cell->args[0]) == "CELL");

  const ast::Form* design = find(&root, "(design");
  REQUIRE(design != nullptr);
  REQUIRE(!design->args.empty());
  CHECK(as_text(design->args[0]) == "DESIGN");
  const ast::Form* cellRef = find(design, "(cellRef");
  REQUIRE(cellRef != nullptr);
  REQUIRE(!cellRef->args.empty());
  CHECK(as_text(cellRef->args[0]) == "CELL");

  const ast::Form* fonts = find(&root, "(unit");
  REQUIRE(fonts != nullptr);

  // -- coverage.edf (ours): keyword levels, expressions, nets, a nested
  // comment, a deliberately invalid document --
  const std::string covText =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/coverage.edf");
  REQUIRE(!covText.empty());

  const cursiv::ParseResult cov =
      cursiv::test::expectCleanParse(*language.language.parser, covText);

  const auto& covRoot = *static_cast<const ast::Form*>(cov.value);
  const ast::Form* connView = find(&covRoot, "(connectivityView");
  REQUIRE(connView != nullptr);
  const ast::Form* instance = find(connView, "(instance");
  REQUIRE(instance != nullptr);
  REQUIRE(!instance->args.empty());
  CHECK(as_text(instance->args[0]) == "U1");
  const ast::Form* net = find(connView, "(connectivityNet");
  REQUIRE(net != nullptr);
  const ast::Form* prop = find(connView, "(property");
  REQUIRE(prop != nullptr);
  REQUIRE(!prop->args.empty());
  CHECK(as_text(prop->args[0]) == "note");
  // The property's typed value is (string "hello \"there\""): read the
  // wrapped decimal or string text back out to prove a converter ran, not
  // just that the shape parsed.
  const ast::Form* iprop = find(connView, "(integerParameterAssign");
  REQUIRE(iprop != nullptr);
  const ast::Form* sum = find(iprop, "(integerSum");
  REQUIRE(sum != nullptr);
  REQUIRE(sum->args.size() == 2);
  const ast::Form* neg = find(iprop, "(integerSubtract");
  REQUIRE(neg != nullptr);

  bool sawNegative = false;
  for (const ast::Value& v : neg->args)
    if (std::holds_alternative<double>(v) && std::get<double>(v) == -3.0)
      sawNegative = true;
  REQUIRE(sawNegative);

  const ast::Form* k3 = find(&covRoot, "(k3KeywordLevel");
  REQUIRE(k3 != nullptr);

  const ast::Form* version = find(&root, "(edifVersion");
  REQUIRE(version);
  REQUIRE(version->args.size() == 3);
  REQUIRE(std::holds_alternative<double>(version->args[0]));
  REQUIRE(std::holds_alternative<double>(version->args[1]));
  REQUIRE(std::holds_alternative<double>(version->args[2]));
  CHECK(std::get<double>(version->args[0]) == 3);
  CHECK(std::get<double>(version->args[1]) == 0);
  CHECK(std::get<double>(version->args[2]) == 0);
  const ast::Form* string = find(prop, "(string");
  REQUIRE(string);
  REQUIRE(string->args.size() == 1);
  CHECK(as_text(string->args[0]) == "hello there");
  for (const char* inserted : {"(and)", "(unknownNativeForm)"}) {
    auto invalid = corpusText;
    invalid.insert(invalid.find_last_of(')'), inserted);
    const auto parsed =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("edif300_grammar_test");
}
