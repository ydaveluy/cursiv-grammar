#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_set>
#include <utility>

#include "bibtex/CoreServices.hpp"
#include "bibtex/ast.hpp"
#include "bibtex/generated/Bibtex/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace ast = bibtex::ast;

namespace {

std::string_view text_of(const ast::ValuePart* part) {
  const auto* const text = cursiv::ast_cast<ast::TextPart>(part);
  return text ? text->text : std::string_view();
}

void the_examples_parse() {
  auto language = cursiv::createLanguage<bibtex::BibtexCoreServices,
                                         bibtex::BibtexSharedCoreServices,
                                         bibtex::install_core_module>();
  const auto parse = [&](std::string_view source) {
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(result.cst().text() == source);
    std::unordered_set<const cursiv::AstNode*> nodes;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
      CHECK(nodes.insert(&node).second);
      language.language.astReflection->visitProperties(
          node, [&](auto, auto, cursiv::AstNode& child) {
            CHECK(child.parent == &node &&
                  result.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (result.value != nullptr) {
      walk(walk, *result.value);
      CHECK(nodes.size() == result.nodes().size());
    }
    return result;
  };
  for (const char* source :
       {"@article{k,title=\"T\",}", "@string{x=\"hi\",}"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const char* source : {"@article{k,,}", "@string{,}"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (std::string_view type :
       {"article", "book", "booklet", "inbook", "incollection", "inproceedings",
        "proceedings", "manual", "mastersthesis", "phdthesis", "misc",
        "techreport", "unpublished", "software", "data-set", "string_other",
        "commentary", "3d"}) {
    const auto source = "@ " + std::string(type) + " (key, title={T})";
    const auto result = parse(source);
    const auto* doc = result.valueAs<ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->declarations.size() == 1);
    const auto* entry = cursiv::ast_cast<ast::Entry>(doc->declarations[0]);
    CHECK(entry && entry->type == type && entry->citekey == "key" &&
          entry->hasKeySeparator && entry->open == "(" && entry->close == ")");
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  constexpr std::string_view mixed = R"bib(ignored words
@ STRING {Prefix = "Hello", another = {world}}
@Software(KeY, TITLE = Prefix # { {nested}
text} # 999999999999999999999999999999, field:name = "100% @literal")
@preamble{Prefix # {end}}
@COMMENT(A (nested) comment)
)bib";
  const auto result = parse(mixed);
  const auto* doc = result.valueAs<ast::Document>();
  REQUIRE(doc);
  REQUIRE(doc->declarations.size() == 4);
  const auto* strings = cursiv::ast_cast<ast::StringDef>(doc->declarations[0]);
  const auto* entry = cursiv::ast_cast<ast::Entry>(doc->declarations[1]);
  const auto* preamble = cursiv::ast_cast<ast::Preamble>(doc->declarations[2]);
  const auto* comment = cursiv::ast_cast<ast::Comment>(doc->declarations[3]);
  CHECK(strings && strings->fields.size() == 2 &&
        strings->fields[0]->name == "Prefix" &&
        text_of(strings->fields[0]->value->parts[0]) == "Hello");
  CHECK(entry && entry->type == "Software" && entry->citekey == "KeY" &&
        entry->fields.size() == 2);
  REQUIRE(entry);
  REQUIRE(entry->fields.size() == 2);
  const auto* value = entry->fields[0]->value;
  CHECK(entry->fields[0]->key == "TITLE" && value && value->parts.size() == 3);
  REQUIRE(value);
  REQUIRE(value->parts.size() == 3);
  CHECK(cursiv::ast_cast<ast::MacroPart>(value->parts[0]) &&
        cursiv::ast_cast<ast::MacroPart>(value->parts[0])->macro.refText ==
            "Prefix");
  CHECK(cursiv::ast_cast<ast::BracedPart>(value->parts[1]) &&
        text_of(value->parts[1]) == " {nested}\ntext");
  CHECK(cursiv::ast_cast<ast::NumberPart>(value->parts[2]) &&
        text_of(value->parts[2]) == "999999999999999999999999999999");
  CHECK(preamble && preamble->value && preamble->value->parts.size() == 2);
  CHECK(comment && comment->raw == "(A (nested) comment)");
  CHECK(cursiv::test::validationHelper(language.language, std::string(mixed))
            .diagnostics.empty());
  for (const auto& [source, code] :
       {std::pair{"@book{}", "bibtex.key"},
        std::pair{"@book{key}", "bibtex.separator"},
        std::pair{"@book{k,title=}", "bibtex.value"},
        std::pair{"@book{k,123field={x}}", "bibtex.field-name"},
        std::pair{"@123{k,title={x}}", "bibtex.entry-type"},
        std::pair{"@book(k,title={x}}", "bibtex.delimiter"},
        std::pair{"@preamble{}", "bibtex.value"},
        std::pair{"@comment(A {unbalanced)", "bibtex.comment-braces"}}) {
    const auto tree = parse(source);
    const auto check =
        cursiv::test::validationHelper(language.language, source);
    CHECK(check.diagnostics.size() == 1);
    CHECK(!check.diagnostics.empty() && check.diagnostics[0].code &&
          *check.diagnostics[0].code == code);
  }
  for (const auto& [dir, name, count] :
       {std::tuple{CURSIV_EXAMPLE_DIR, "references.bib", std::size_t{3}},
        std::tuple{CURSIV_EXAMPLE_DIR, "refs.bib", std::size_t{198}},
        std::tuple{CURSIV_TEST_DIR, "kinds.bib", std::size_t{11}}}) {
    const auto source = cursiv::test::readFile(std::string(dir) + "/" + name);
    const auto tree = parse(source);
    const auto* document = tree.valueAs<ast::Document>();
    REQUIRE(document);
    CHECK(document->declarations.size() == count);
  }
  for (const auto source :
       {"junk % @misc{fake,title={X}}\n@misc{real,title={Y}}",
        "junk\n% @misc{fake,title={X}}\n@misc{real,title={Y}}",
        "junk % ignored\r@misc{fake,title={X}}\n@misc{real,title={Y}}"}) {
    const auto tree = parse(source);
    const auto* document = tree.valueAs<ast::Document>();
    REQUIRE(document);
    REQUIRE(document->declarations.size() == 1);
    const auto* real = cursiv::ast_cast<ast::Entry>(document->declarations[0]);
    CHECK(real && real->citekey == "real" && real->fields.size() == 1 &&
          real->fields[0]->value->parts.size() == 1 &&
          text_of(real->fields[0]->value->parts[0]) == "Y");
  }
  for (const auto source :
       {"junk% ignored @misc{fake,title={X}}\n@misc{real,title={Y}}",
        "\v% ignored @misc{fake,title={X}}\n@misc{real,title={Y}}",
        "\f% ignored @misc{fake,title={X}}\n@misc{real,title={Y}}"}) {
    const auto tree = parse(source);
    const auto* document = tree.valueAs<ast::Document>();
    REQUIRE(document);
    CHECK(document->declarations.size() == 2);
  }
  for (const auto source : {"", "% comment\n"}) {
    const auto tree = parse(source);
    const auto* document = tree.valueAs<ast::Document>();
    REQUIRE(document);
    CHECK(document->declarations.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bibtex_grammar_test");
}
