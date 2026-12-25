// The grammar lane: every file of example/ parses clean, and a few field
// values read back out of one document confirm the AST is not just
// structurally right but holds what the source actually wrote.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "hexpat/CoreServices.hpp"
#include "hexpat/ast.hpp"
#include "imports_arrays.hpp"
#include "native_followup_cases.hpp"

namespace {

const hexpat::ast::Document* parse_document(
    const cursiv::CoreLanguage<hexpat::HexpatCoreServices,
                               hexpat::HexpatSharedCoreServices>& language,
    const std::string& text, const std::string& label,
    std::vector<cursiv::ParseResult>& retained) {
  // The result owns the AST arena. Readback pointers must not outlive it.
  retained.push_back(
      cursiv::test::expectCleanParse(*language.language.parser, text, label));
  const auto* const document = retained.back().valueAs<hexpat::ast::Document>();
  CHECK(document != nullptr);
  return document;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<hexpat::HexpatCoreServices,
                                               hexpat::HexpatSharedCoreServices,
                                               hexpat::install_core_module>();

  hexpat_native_followup::run(language.language);
  hexpat_imports_arrays::run(language.language);

  const std::filesystem::path exampleDir = CURSIV_EXAMPLE_DIR;
  std::vector<std::filesystem::path> files;
  for (const auto& entry : std::filesystem::directory_iterator(exampleDir))
    if (entry.is_regular_file()) files.push_back(entry.path());
  REQUIRE(!files.empty());

  std::vector<cursiv::ParseResult> retained;
  const hexpat::ast::Document* dexDoc = nullptr;
  std::string dexText;
  for (const auto& path : files) {
    std::string text = cursiv::test::readFile(path.string());
    const hexpat::ast::Document* doc =
        parse_document(language, text, path.filename().string(), retained);
    if (path.filename() == "dex.hexpat") {
      dexText = std::move(text);
      dexDoc = doc;
    }
  }
  // A construct the three-file corpus never exercises (for/ternary/try-catch/
  // sizeof/typenameof/io direction/section-name/generic using) still has to
  // parse: this fixture is ours, so it lives under tests/, not example/, and
  // never counts toward the corpus totals.
  {
    const std::filesystem::path coverage =
        std::filesystem::path(CURSIV_TEST_DIR) / "fixtures/coverage.hexpat";
    const std::string text = cursiv::test::readFile(coverage.string());
    parse_document(language, text, "fixtures/coverage.hexpat", retained);
  }

  // Read real field values back out of dex.hexpat: the first import, and the
  // first struct's name and declarators, catching a converter that silently
  // yields the wrong span even though the tree shape is right.
  REQUIRE(dexDoc != nullptr);

  const hexpat::ast::Import* import = nullptr;
  const hexpat::ast::Struct* headerItem = nullptr;
  for (const hexpat::ast::Item* item : dexDoc->items) {
    if (import == nullptr &&
        item->type == &cursiv::kAstTypeTag<hexpat::ast::Import>)
      import = static_cast<const hexpat::ast::Import*>(item);
    if (headerItem == nullptr &&
        item->type == &cursiv::kAstTypeTag<hexpat::ast::Struct>) {
      const auto* s = static_cast<const hexpat::ast::Struct*>(item);
      if (s->name == "header_item") headerItem = s;
    }
  }

  REQUIRE(import != nullptr);
  REQUIRE(import->parts.size() == 2);
  CHECK(import->parts[0] == "type");
  CHECK(import->parts[1] == "leb128");

  REQUIRE(headerItem != nullptr);
  REQUIRE(headerItem->body != nullptr);
  REQUIRE(headerItem->body->items.size() == 23);

  const hexpat::ast::Item* first = headerItem->body->items[0];
  REQUIRE(first->type == &cursiv::kAstTypeTag<hexpat::ast::StructMember>);
  const auto* member = static_cast<const hexpat::ast::StructMember*>(first);
  REQUIRE(member->type != nullptr);
  CHECK(member->type->name == "u8");
  REQUIRE(member->declarators.size() == 1);
  CHECK(member->declarators[0]->name == "magic");
  CHECK(member->declarators[0]->hasBrackets);
}

// A `>` closes the arguments of a type, whatever operator stands before it.
void a_template_argument_ends_at_the_first_angle_bracket() {
  const auto language = cursiv::createLanguage<hexpat::HexpatCoreServices,
                                               hexpat::HexpatSharedCoreServices,
                                               hexpat::install_core_module>();
  // The operator at the top of the argument `text`.
  const auto operatorOf = [&](const std::string& text) -> std::string {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "struct S { A<" + text + "> a; };", text);
    std::string op;
    for (const auto* node : result.nodes())
      if (const auto* arg = cursiv::ast_cast<hexpat::ast::TypeArg>(node))
        if (const auto* binary =
                cursiv::ast_cast<hexpat::ast::BinaryExpr>(arg->expr))
          op = binary->op;
    return op;
  };
  for (const std::string op :
       {"*", "+", "<<", "<", "<=", "==", "^^", "&", "^", "|", "&&", "||"})
    CHECK(operatorOf("1 " + op + " 2") == op);
  CHECK(operatorOf("1 + 2 | 3 * 4") == "|");
  CHECK(operatorOf("(1 > 2)") == ">");
  CHECK(operatorOf("x ? 1 | 2 : 3 | 4").empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  a_template_argument_ends_at_the_first_angle_bracket();
  return cursiv::test::report("hexpat_grammar_test");
}
