// The grammar test of this language: every document under example/ parses
// clean, and the tree's root is a Diagram.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "d2/CoreServices.hpp"
#include "d2/ast.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<d2::D2CoreServices, d2::D2SharedCoreServices,
                             d2::install_core_module>();

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".d2")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<d2::ast::Diagram>();
      CHECK(root != nullptr);
    }
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, R"(vars: {x: value}
plain: $ {x}
quoted: "before $  {x} after"
path: 'C:\'
block: |🔥md text | remains inside🔥|
)");
    const auto* doc = cursiv::ast_cast<d2::ast::Diagram>(result.value);

    REQUIRE(doc);
    REQUIRE(doc->statements.size() == 5);
    const auto* plain = cursiv::ast_cast<d2::ast::Key>(doc->statements[1]);
    const auto* quoted = cursiv::ast_cast<d2::ast::Key>(doc->statements[2]);
    const auto* path = cursiv::ast_cast<d2::ast::Key>(doc->statements[3]);
    const auto* block = cursiv::ast_cast<d2::ast::Key>(doc->statements[4]);
    const auto* text =
        plain ? cursiv::ast_cast<d2::ast::Text>(plain->value) : nullptr;
    const auto* quote =
        quoted ? cursiv::ast_cast<d2::ast::QuotedText>(quoted->value) : nullptr;
    const auto* single =
        path ? cursiv::ast_cast<d2::ast::SingleText>(path->value) : nullptr;
    const auto* multiline =
        block ? cursiv::ast_cast<d2::ast::BlockText>(block->value) : nullptr;
    const auto* sub =
        text && text->parts.size() == 1
            ? cursiv::ast_cast<d2::ast::Substitution>(text->parts[0])
            : nullptr;
    const auto* raw = single && single->parts.size() == 1
                          ? cursiv::ast_cast<d2::ast::Chunk>(single->parts[0])
                          : nullptr;
    REQUIRE(sub);
    REQUIRE(sub->path);
    REQUIRE(sub->path->parts.size() == 1);
    REQUIRE(quote);
    REQUIRE(quote->parts.size() == 3);
    REQUIRE(cursiv::ast_cast<d2::ast::Substitution>(quote->parts[1]));
    REQUIRE(raw);
    CHECK(raw->raw == R"(C:\)");
    REQUIRE(multiline);
    CHECK(multiline->parts.size() == 1);
  }
  {
    // Between double quotes, `#` and leading white space are text.
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "a: \"#fff\"\nb: \"  # x\" # comment\n");
    const auto* doc = cursiv::ast_cast<d2::ast::Diagram>(result.value);
    REQUIRE(doc);
    REQUIRE(doc->statements.size() == 2);
    const std::string_view expected[] = {"#fff", "  # x"};
    for (std::size_t i = 0; i < 2; ++i) {
      const auto* key = cursiv::ast_cast<d2::ast::Key>(doc->statements[i]);
      const auto* text =
          key ? cursiv::ast_cast<d2::ast::QuotedText>(key->value) : nullptr;
      REQUIRE(text);
      REQUIRE(text->parts.size() == 1);
      const auto* chunk = cursiv::ast_cast<d2::ast::Chunk>(text->parts[0]);
      REQUIRE(chunk);
      CHECK(chunk->raw == expected[i]);
    }
  }
  {
    // A block ends with the symbols it starts with. Its tag may hold a `|`.
    const std::string_view blocks[] = {
        "|md a |",       "|md a\n`|",      "|x| b|",     "| |",
        "||md a | b ||", "|`md a | b ``|", "||m|| \n||", "|-` a -| -`|"};
    std::string source;
    for (const auto block : blocks)
      source += "a: " + std::string(block) + " {b}\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = cursiv::ast_cast<d2::ast::Diagram>(result.value);
    REQUIRE(doc);
    REQUIRE(doc->statements.size() == std::size(blocks));
    for (std::size_t i = 0; i < std::size(blocks); ++i) {
      const auto* key = cursiv::ast_cast<d2::ast::Key>(doc->statements[i]);
      const auto* text =
          key ? cursiv::ast_cast<d2::ast::BlockText>(key->value) : nullptr;
      REQUIRE(text);
      REQUIRE(text->parts.size() == 1);
      const auto* chunk = cursiv::ast_cast<d2::ast::Chunk>(text->parts[0]);
      REQUIRE(chunk);
      CHECK(chunk->raw == blocks[i]);
      CHECK(key->block);
    }
  }
  for (const std::string source : {
           R"($key: value
single: 'price $x'
escaped: \$x
quoted: "price \$x"
block: |md price $x |
final: price$
)",
           "a: $x\n", "a: price $x\n", "a: \"price $x\"\n"}) {
    const bool invalid = source.starts_with("a:");
    auto document = language.shared->documentFactory->fromString(
        source, "file:///native-dollar.d2", cursiv::kNoCancel);
    REQUIRE(document->parseResult.accepted);
    REQUIRE(!document->parseResult.cst().recovered());
    CHECK(document->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    bool substitution_error = false;
    for (const auto& diagnostic : diagnostics)
      substitution_error |=
          diagnostic.code && *diagnostic.code == "d2.substitution";
    CHECK(substitution_error == invalid);
    CHECK(invalid || diagnostics.empty());
  }
  for (const auto source :
       {R"(a: "x" b)", R"(a: {b: "x" c})", R"(a: ["x" "y"])", "a: |x|", "a: ||",
        "a: |`|`|", "a: |`md x|", "a: ||md x |", "a: |``md x`|"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "config: [\"note\"; 42; true]\n"
        "node: {shape: circle}\n"
        "start -> end: connects {style.stroke: blue}\n");
    const auto* doc = cursiv::ast_cast<d2::ast::Diagram>(result.value);
    const auto* config =
        doc && doc->statements.size() == 3
            ? cursiv::ast_cast<d2::ast::Key>(doc->statements[0])
            : nullptr;
    const auto* values =
        config ? cursiv::ast_cast<d2::ast::Array>(config->value) : nullptr;
    const auto* edge = doc && doc->statements.size() == 3
                           ? cursiv::ast_cast<d2::ast::Key>(doc->statements[2])
                           : nullptr;

    REQUIRE(values);
    REQUIRE(values->values.size() == 3);
    REQUIRE(edge);
    REQUIRE(edge->hops.size() == 1);
    REQUIRE(edge->value);
    REQUIRE(edge->block);
    CHECK(edge->block->statements.size() == 1);
  }
  for (const auto source :
       {R"(["bare"])", R"(config: ["note"] {shape: circle})",
        R"(start -> end [ : "connects" ])", "a: {} {}"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("d2_grammar_test");
}
