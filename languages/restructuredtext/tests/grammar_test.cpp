// The smoke test of the language: build the container the way a workspace
// does, read every sample, and check the trees.

#include <chrono>
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_block_regressions.hpp"
#include "native_followup.hpp"
#include "native_inline_regressions.hpp"
#include "restructuredtext/CoreServices.hpp"
#include "restructuredtext/ast.hpp"

namespace {

using restructuredtext::ast::Block;
using restructuredtext::ast::Document;
using restructuredtext::ast::Section;

// A paragraph joined across lines holds the line break between them.
bool joined(const restructuredtext::ast::Paragraph& p) {
  for (const auto& span : p.spans) {
    if (const auto* text = std::get_if<std::string>(&span);
        text != nullptr && (*text == "\n" || *text == "\r\n"))
      return true;
  }
  return false;
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<
      restructuredtext::RestructuredtextCoreServices,
      restructuredtext::RestructuredtextSharedCoreServices,
      restructuredtext::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, ".. code-block:: python\n\n   print(1)\n");

    const auto* doc = r.valueAs<restructuredtext::ast::Document>();
    REQUIRE(doc);
    REQUIRE(!doc->blocks.empty());
    REQUIRE(std::holds_alternative<restructuredtext::ast::Directive*>(
        doc->blocks[0]));
    const auto* directive =
        std::get<restructuredtext::ast::Directive*>(doc->blocks[0]);
    REQUIRE(directive);
    CHECK(directive->header == "code-block:: python");
    REQUIRE(directive->body);
    REQUIRE(!directive->body->entries.empty());
    REQUIRE(
        std::holds_alternative<std::string_view>(directive->body->entries[0]));
    CHECK(std::get<std::string_view>(directive->body->entries[0]) ==
          "print(1)");
  }
}

namespace {

void sections_sample(const cursiv::Parser& parser) {
  const std::string text = cursiv::test::readFile(CURSIV_SECTIONS_SAMPLE);
  CHECK(!text.empty());
  const auto result =
      cursiv::test::expectCleanParse(parser, text, CURSIV_SECTIONS_SAMPLE);
  const auto* const root = result.valueAs<Document>();
  REQUIRE(root != nullptr);
  const Document& doc = *root;

  int sections = 0;
  const Section* overview = nullptr;
  const Section* nested = nullptr;
  for (const Block& block : doc.blocks) {
    const auto* const s = std::get_if<Section*>(&block);
    if (s == nullptr) continue;
    ++sections;
    if (overview == nullptr)
      overview = *s;
    else if (nested == nullptr)
      nested = *s;
  }
  REQUIRE(sections == 2);
  CHECK(overview->underline == "=");
  CHECK(nested->underline == "-");

  // Overview's own body: five block-start markers -- and, since
  // every one of them was refused right after running prose with
  // no blank line, a multi-line paragraph precedes each. Nested
  // Section is not among these: it opens a sibling of its own.
  const auto body = restructuredtext::ast::section_body(doc, overview);
  int bullets = 0, enums = 0, lineBlocks = 0, comments = 0, paragraphs = 0;
  bool sawJoined = false;
  for (const auto& element : body) {
    if (std::holds_alternative<restructuredtext::ast::BulletItem*>(element))
      ++bullets;
    else if (std::holds_alternative<restructuredtext::ast::EnumItem*>(element))
      ++enums;
    else if (std::holds_alternative<restructuredtext::ast::LineBlock*>(element))
      ++lineBlocks;
    else if (std::holds_alternative<restructuredtext::ast::Comment*>(element))
      ++comments;
    else if (const auto* const p =
                 std::get_if<restructuredtext::ast::Paragraph*>(&element)) {
      ++paragraphs;
      sawJoined = sawJoined || joined(**p);
    }
  }
  CHECK(bullets == 3);
  CHECK(enums == 2);
  CHECK(lineBlocks == 1);
  CHECK(comments == 2);
  CHECK(paragraphs == 6);
  CHECK(sawJoined);

  const auto nestedBody = restructuredtext::ast::section_body(doc, nested);
  REQUIRE(nestedBody.size() == 1);
  const auto* const nestedParagraph =
      std::get_if<restructuredtext::ast::Paragraph*>(&nestedBody[0]);
  REQUIRE(nestedParagraph != nullptr);
  CHECK(joined(**nestedParagraph));
}

void corpus_samples(const cursiv::Parser& parser) {
  for (const char* path : {CURSIV_EXAMPLE_DIR "/pep-0257.rst",
                           CURSIV_EXAMPLE_DIR "/pep-0394.rst"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }
}

void inline_sample(const cursiv::Parser& parser) {
  const std::string text = cursiv::test::readFile(CURSIV_INLINE_SAMPLE);
  CHECK(!text.empty());
  const auto result =
      cursiv::test::expectCleanParse(parser, text, CURSIV_INLINE_SAMPLE);
  const auto* const root = result.valueAs<Document>();
  REQUIRE(root != nullptr);
  const Document& doc = *root;

  bool sawEmphasis = false, sawStrong = false, sawLiteral = false,
       sawReference = false, sawTarget = false, sawHyperlink = false,
       sawInterpretedText = false;
  for (const Block& block : doc.blocks) {
    const auto* const p =
        std::get_if<restructuredtext::ast::Paragraph*>(&block);
    if (p == nullptr || *p == nullptr) continue;
    for (const auto& span : (*p)->spans) {
      if (std::holds_alternative<restructuredtext::ast::Emphasis*>(span))
        sawEmphasis = true;
      else if (std::holds_alternative<restructuredtext::ast::Strong*>(span))
        sawStrong = true;
      else if (std::holds_alternative<restructuredtext::ast::Literal*>(span))
        sawLiteral = true;
      else if (std::holds_alternative<restructuredtext::ast::Reference*>(span))
        sawReference = true;
      else if (std::holds_alternative<restructuredtext::ast::HyperlinkTarget*>(
                   span))
        sawTarget = true;
      else if (std::holds_alternative<restructuredtext::ast::Hyperlink*>(span))
        sawHyperlink = true;
      else if (std::holds_alternative<restructuredtext::ast::InterpretedText*>(
                   span))
        sawInterpretedText = true;
    }
  }
  CHECK(sawEmphasis);
  CHECK(sawStrong);
  CHECK(sawLiteral);
  CHECK(sawReference);
  CHECK(sawTarget);
  CHECK(sawHyperlink);
  CHECK(sawInterpretedText);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<
      restructuredtext::RestructuredtextCoreServices,
      restructuredtext::RestructuredtextSharedCoreServices,
      restructuredtext::install_core_module>();

  rst_native_followup(language.language);
  rst_blocks::run(language.language);

  sections_sample(*language.language.parser);
  inline_sample(*language.language.parser);
  corpus_samples(*language.language.parser);

  // A comment's body is the indented block after it, at any indentation and
  // across a blank line: none of its lines opens a paragraph of its own.
  {
    const std::string text =
        ".. a comment\n  its body, indented two\n\n  and after a blank line\n"
        "\nTitle\n=====\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* const doc = static_cast<const Document*>(result.value);

    REQUIRE(doc != nullptr);
    REQUIRE(doc->blocks.size() == 2);
    const auto* const comment =
        std::get_if<restructuredtext::ast::Comment*>(&doc->blocks[0]);
    REQUIRE(comment != nullptr);
    REQUIRE((*comment)->bodyLines.size() == 2);
    CHECK(std::holds_alternative<Section*>(doc->blocks[1]));
  }

  // A transition between two blocks, and list items with no text.
  {
    const std::string text = "A paragraph.\n\n-----\n\n-\n- b\n\n1.\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* const doc = static_cast<const Document*>(result.value);

    REQUIRE(doc != nullptr);
    REQUIRE(doc->blocks.size() == 5);
    const auto* const empty =
        std::get_if<restructuredtext::ast::BulletItem*>(&doc->blocks[2]);
    const auto* const number =
        std::get_if<restructuredtext::ast::EnumItem*>(&doc->blocks[4]);
    REQUIRE(std::holds_alternative<restructuredtext::ast::Transition*>(
        doc->blocks[1]));
    REQUIRE(empty != nullptr);
    CHECK((*empty)->body.empty());
    REQUIRE(number != nullptr);
    CHECK((*number)->body.empty());
  }

  // A title's underline or overline is any punctuation byte, the text ending
  // on it or not.
  for (const char* const sample : {"Title\n~~~~~\n\npara\n", "Title\n~~~~~",
                                   "#####\nTitle\n#####\n\npara\n"}) {
    const std::string text = sample;
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* const doc = static_cast<const Document*>(result.value);

    REQUIRE(doc != nullptr);
    REQUIRE(!doc->blocks.empty());
    const auto* const section = std::get_if<Section*>(&doc->blocks[0]);
    REQUIRE(section != nullptr);
    REQUIRE((*section)->title.size() == 1);
    CHECK((*section)->underline == "~" || (*section)->underline == "#");
  }

  // An overline is as short as its title; without an underline, it is text.
  for (const auto& [sample, title] :
       {std::pair{"==\nGo\n==\n", true}, std::pair{"=\nA\n=", true},
        std::pair{"==\nb\n", false}, std::pair{"|\n| b\n", false},
        std::pair{"|\n| b\n|\n| c\n", false},
        std::pair{"-\n- a\n-\n- b\n", false},
        std::pair{"..\nGo\n..\n", false}}) {
    const std::string text = sample;
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* const doc = static_cast<const Document*>(result.value);

    REQUIRE(doc != nullptr);
    REQUIRE(!doc->blocks.empty());
    CHECK(std::holds_alternative<Section*>(doc->blocks[0]) == title);
  }

  // Indentation nests: an item's second paragraph, a definition, and a quote
  // indented past the definition, inside it.
  {
    const std::string text =
        "- item\n\n  second paragraph\n\nterm\n  definition\n\n   a quote\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* const doc = static_cast<const Document*>(result.value);

    REQUIRE(doc != nullptr);
    REQUIRE(doc->blocks.size() == 2);
    const auto* const item =
        std::get_if<restructuredtext::ast::BulletItem*>(&doc->blocks[0]);
    const auto* const definition =
        std::get_if<restructuredtext::ast::DefinitionItem*>(&doc->blocks[1]);
    REQUIRE(item != nullptr);
    REQUIRE((*item)->body.size() == 2);
    REQUIRE(definition != nullptr);
    REQUIRE((*definition)->body.size() == 2);
    CHECK(std::holds_alternative<restructuredtext::ast::BlockQuote*>(
        (*definition)->body[1]));
  }

  // A mark inside the lines of an item is text; it opens a block at the start
  // of one, after a blank line.
  for (const std::string mark : {"- c", "1. c", "| c", ".. c"}) {
    for (const std::string end : {"", "\n"}) {
      const std::string running = "- a\n  b " + mark + end;
      const std::string opening = "- a\n  b\n\n  " + mark + end;
      const auto item = [&](const cursiv::ParseResult& result) {
        const auto* const doc = static_cast<const Document*>(result.value);
        return doc && doc->blocks.size() == 1
                   ? std::get_if<restructuredtext::ast::BulletItem*>(
                         &doc->blocks[0])
                   : nullptr;
      };
      const auto one =
          cursiv::test::expectCleanParse(*language.language.parser, running);
      const auto two =
          cursiv::test::expectCleanParse(*language.language.parser, opening);

      REQUIRE(item(one) != nullptr);
      REQUIRE((*item(one))->body.size() == 1);
      const auto* const lines = std::get_if<restructuredtext::ast::Paragraph*>(
          &(*item(one))->body[0]);
      REQUIRE(lines != nullptr);
      CHECK((*lines)->spans.size() == (mark == "1. c" ? 6 : 5));
      CHECK(std::get<std::string>((*lines)->spans.back()) == "c");
      REQUIRE(item(two) != nullptr);
      REQUIRE((*item(two))->body.size() == 2);
      CHECK(!std::holds_alternative<restructuredtext::ast::Paragraph*>(
          (*item(two))->body[1]));
    }
  }

  // Lines indented past those of an item are a quote inside it.
  for (const std::string text :
       {"- a b\n  c::\n\n    code\n\n- d\n", "- a\n  - c\n\n    b\n- d",
        "- a\n  | e\n    b\n- d\n"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* const doc = static_cast<const Document*>(result.value);

    REQUIRE(doc != nullptr);
    REQUIRE(doc->blocks.size() == 2);
    const auto* const item =
        std::get_if<restructuredtext::ast::BulletItem*>(&doc->blocks[0]);
    REQUIRE(item != nullptr);
    REQUIRE((*item)->body.size() == 2);
    CHECK(std::holds_alternative<restructuredtext::ast::Paragraph*>(
        (*item)->body[0]));
    CHECK(std::holds_alternative<restructuredtext::ast::BlockQuote*>(
        (*item)->body[1]));
  }

  // Docutils preserves a dangling backtick as literal text.
  {
    const std::string broken = "See `code with no closer.\n";
    cursiv::test::expectCleanParse(*language.language.parser, broken);
  }

  // A long block has one reading, so it parses at once. Indented text under
  // explicit markup is its body, a block quote follows only another block,
  // and a paragraph runs up to a blank line.
  {
    std::string body, plain;
    for (int i = 1; i <= 800; ++i)
      body += "   line " + std::to_string(i) + " of body\n";
    for (int i = 1; i <= 3000; ++i)
      plain += "plain line " + std::to_string(i) + "\n";
    const auto quick = [&](const std::string& text, auto check) {
      const auto start = std::chrono::steady_clock::now();
      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      const auto elapsed = std::chrono::steady_clock::now() - start;
      const auto* const doc = static_cast<const Document*>(result.value);
      return elapsed < std::chrono::seconds(2) && !result.cst().recovered() &&
             doc != nullptr && check(*doc);
    };
    namespace ast = restructuredtext::ast;
    REQUIRE(quick(".. note::\n\n" + body, [](const Document& doc) {
      const auto* const directive =
          doc.blocks.size() == 1 ? std::get_if<ast::Directive*>(&doc.blocks[0])
                                 : nullptr;
      return directive != nullptr && (*directive)->body != nullptr &&
             (*directive)->body->entries.size() == 1600;
    }));
    REQUIRE(quick(".. a comment\n\n" + body, [](const Document& doc) {
      const auto* const comment =
          doc.blocks.size() == 1 ? std::get_if<ast::Comment*>(&doc.blocks[0])
                                 : nullptr;
      return comment != nullptr && (*comment)->bodyLines.size() == 800;
    }));
    REQUIRE(quick(
        ".. _site: https://example.org/\n" + body, [](const Document& doc) {
          const auto* const target =
              doc.blocks.size() == 1
                  ? std::get_if<ast::ExplicitTarget*>(&doc.blocks[0])
                  : nullptr;
          return target != nullptr && (*target)->continuation != nullptr &&
                 (*target)->continuation->entries.size() == 1600;
        }));
    REQUIRE(quick(
        ".. note::\n\n   body\n\n..\n\n   a quote\n", [](const Document& doc) {
          return doc.blocks.size() == 3 &&
                 std::holds_alternative<ast::Directive*>(doc.blocks[0]) &&
                 std::holds_alternative<ast::Comment*>(doc.blocks[1]) &&
                 std::holds_alternative<ast::BlockQuote*>(doc.blocks[2]);
        }));
    REQUIRE(quick(plain, [](const Document& doc) {
      const auto* const paragraph =
          doc.blocks.size() == 1 ? std::get_if<ast::Paragraph*>(&doc.blocks[0])
                                 : nullptr;
      return paragraph != nullptr && joined(**paragraph);
    }));
    CHECK(quick("first line\nsecond line", [](const Document& doc) {
      const auto* const paragraph =
          doc.blocks.size() == 1 ? std::get_if<ast::Paragraph*>(&doc.blocks[0])
                                 : nullptr;
      return paragraph != nullptr && joined(**paragraph);
    }));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_inline_regressions();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("restructuredtext_grammar_test");
}
