#include "audit_regressions.hpp"
#include "native_regressions.hpp"
// The grammar end to end: every document under example/ and tests/ parses
// clean (recovered() false, no diagnostics, the right root type), and a few
// real field values come back out of one document's AST.

#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "webidl/CoreServices.hpp"
#include "webidl/ast.hpp"
#include "webidl/generated/Webidl/Module.hpp"

namespace {

namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      webidl::generated::Webidl::createParser();
  return *p;
}

const webidl::ast::Attribute* find_attribute(
    std::span<webidl::ast::Member* const> members, std::string_view name) {
  for (const webidl::ast::Member* const m : members) {
    if (m->type != &cursiv::kAstTypeTag<webidl::ast::Attribute>) continue;
    const auto& attr = *static_cast<const webidl::ast::Attribute*>(m);
    if (attr.name == name) return &attr;
  }
  return nullptr;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<webidl::WebidlCoreServices,
                                               webidl::WebidlSharedCoreServices,
                                               webidl::install_core_module>();
  native_regressions(language.language);
  std::vector<fs::path> docs;
  // `coverage.webidl` lives beside this test, not in the corpus: it covers
  // the constructs the two shipped examples never reach.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".webidl")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path readback_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), text, doc.filename().string());

    const auto* const root = result.valueAs<webidl::ast::Document>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "html_link_element.webidl") readback_doc = doc;
  }

  REQUIRE(!readback_doc.empty());

  // Read real field values out of one document's AST: a converter or a
  // wrongly-shadowed member would still leave `recovered()` false and the
  // root type right, so only reading the fields back catches it.
  const std::string text = cursiv::test::readFile(readback_doc.string());
  const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
  const auto& document =
      *static_cast<const webidl::ast::Document*>(result.value);
  REQUIRE(document.definitions.size() == 1);

  const webidl::ast::Definition* const def = document.definitions[0];
  REQUIRE(def->type == &cursiv::kAstTypeTag<webidl::ast::Interface>);
  const auto& iface = *static_cast<const webidl::ast::Interface*>(def);

  CHECK(iface.name == "HTMLLinkElement");
  CHECK(iface.base == "HTMLElement");
  REQUIRE(!iface.partial_);
  REQUIRE(iface.attrs.size() == 2);
  CHECK(iface.attrs[0]->name == "Exposed");
  REQUIRE(iface.attrs[0]->rhs);
  REQUIRE(iface.attrs[0]->rhs->type ==
          &cursiv::kAstTypeTag<webidl::ast::IdentifierValue>);
  CHECK(static_cast<const webidl::ast::IdentifierValue*>(iface.attrs[0]->rhs)
            ->text == "Window");
  CHECK(iface.attrs[1]->name == "HTMLConstructor");
  REQUIRE(iface.attrs[1]->rhs == nullptr);
  REQUIRE(iface.members.size() == 21);

  const webidl::ast::Attribute* const disabled =
      find_attribute(iface.members, "disabled");
  REQUIRE(disabled != nullptr);
  REQUIRE(disabled->type->type ==
          &cursiv::kAstTypeTag<webidl::ast::PrimitiveType>);
  CHECK(static_cast<const webidl::ast::PrimitiveType*>(disabled->type)->kind ==
        webidl::ast::Primitive::boolean_);
  REQUIRE(disabled->attrs.size() == 2);
  CHECK(disabled->attrs[0]->name == "Reflect");
  CHECK(disabled->attrs[1]->name == "Measure");

  const webidl::ast::Attribute* const href =
      find_attribute(iface.members, "href");
  REQUIRE(href != nullptr);
  REQUIRE(href->type->type == &cursiv::kAstTypeTag<webidl::ast::StringType>);
  CHECK(static_cast<const webidl::ast::StringType*>(href->type)->name ==
        "USVString");

  const webidl::ast::Attribute* const sheet =
      find_attribute(iface.members, "sheet");
  REQUIRE(sheet != nullptr);
  REQUIRE(sheet->readonly_);
  REQUIRE(sheet->type->nullable);
  REQUIRE(sheet->type->type == &cursiv::kAstTypeTag<webidl::ast::NamedType>);
  CHECK(static_cast<const webidl::ast::NamedType*>(sheet->type)->name ==
        "StyleSheet");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("webidl_grammar_test");
}
