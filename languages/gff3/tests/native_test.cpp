#include <string>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "gff3/CoreServices.hpp"

void source_format_cases(const auto& language) {
  for (const char* directive :
       {"##gff-version3", "##gff-version 3.", "##gff-version 3.x",
        "##gff-version 3.1.26.1", "##gff-version 3 extra"}) {
    auto validation = cursiv::test::validationHelper(
        language.language, std::string(directive) + '\n');
    REQUIRE(validation.diagnostics.size() == 1);
    CHECK(validation.diagnostics[0].code == "gff3.version");
    validation.dispose();
  }
  for (const char* directive :
       {"##gff-version 3", "##gff-version 3.1", "##gff-version\t3.1.26  "}) {
    auto validation = cursiv::test::validationHelper(
        language.language, std::string(directive) + '\n');
    CHECK(validation.diagnostics.empty());
    validation.dispose();
  }
  struct Case {
    const char* row;
    const char* code;
  };
  for (const Case c :
       {Case{"chr1\t.\tmatch\t1\t23\t.\t+\t.\tTarget=EST23 1 21;Gap=M8 D3 M6 "
             "I1 M6",
             ""},
        {"chr1\t.\tmatch\t100\t129\t.\t+\t.\tTarget=p101 1 10 -;Gap=M3 I1 M2 "
         "D1 M4",
         ""},
        {"chr1\t.\tmatch\t1\t23\t.\t+\t.\tTarget=id%20with%20spaces 0001 "
         "999999999999999999999999999999999 +;Gap=M3 F1 M4 R1 M2",
         ""},
        {"chr%20one%2F%3E%CE%B1\tsource%25name\tgene\t1\t9\t.\t+\t.\tNote=a%"
         "01b%7F",
         ""},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\ttarget=application data;gap=also "
         "application data",
         ""},
        {"chr one\t.\tgene\t1\t9\t.\t+\t.\t.", "gff3.seqid"},
        {"chr/one\t.\tgene\t1\t9\t.\t+\t.\t.", "gff3.seqid"},
        {"α\t.\tgene\t1\t9\t.\t+\t.\t.", "gff3.seqid"},
        {"chr%Q1\t.\tgene\t1\t9\t.\t+\t.\t.", "gff3.seqid"},
        {"chr1\tsource%\tgene\t1\t9\t.\t+\t.\t.", "gff3.field-escape"},
        {"chr1\tsource\x01\tgene\t1\t9\t.\t+\t.\t.", "gff3.field-escape"},
        {"chr1\t\tgene\t1\t9\t.\t+\t.\t.", "gff3.field"},
        {"chr1\t.\t\t1\t9\t.\t+\t.\t.", "gff3.field"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tName=raw\x01", "gff3.escape"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tname&other=x", "gff3.attribute-key"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tTarget=id", "gff3.target"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tTarget=id 0 2", "gff3.target"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tTarget=id 3 2", "gff3.target"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tTarget=id 1 2 ?", "gff3.target"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tTarget=id 1 2 + extra", "gff3.target"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tTarget=id 1 2,other 1 2",
         "gff3.target"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tGap=M", "gff3.gap"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tGap=X2", "gff3.gap"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tGap=M3D2", "gff3.gap"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tGap=M1.5", "gff3.gap"},
        {"chr1\t.\tgene\t1\t9\t.\t+\t.\tGap=M-1", "gff3.gap"}}) {
    const std::string source = std::string("##gff-version 3\n") + c.row + '\n';
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, c.row);
    CHECK(parsed.cst().text() == source);
    auto validation = cursiv::test::validationHelper(language.language, source);
    if (std::string_view(c.code).empty()) {
      CHECK(validation.diagnostics.empty());
    } else {
      REQUIRE(validation.diagnostics.size() == 1);
      CHECK(validation.diagnostics[0].code == c.code);
    }
    validation.dispose();
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<gff3::Gff3CoreServices,
                                               gff3::Gff3SharedCoreServices,
                                               gff3::install_core_module>();
  source_format_cases(language);
  for (const char* row : {"chr1\t.\tCDS\t1\t9\t.\t+\t.\tID=c1",
                          "chr1\t.\tSO:0000316\t1\t9\t.\t+\t.\tID=c1",
                          "chr1\t.\tgene\t1\t9\t.\t+\t.\tNote=a&b",
                          "chr1\t.\tgene\t1\t9\t.\t+\t.\tnote%Q1=raw"}) {
    const std::string source = std::string("##gff-version 3\n") + row + '\n';
    cursiv::test::expectCleanParse(*language.language.parser, source, row);

    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.size() == 1);
  }
  {
    const std::string source =
        "##gff-version 3\n"
        "chr1\t.\tCDS\t1\t9\t.\t+\t0\tID=c1;note%3Dkey=a%26b%3Dc\n";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = parsed.valueAs<gff3::ast::Document>();
    const auto* feature = doc && doc->lines.size() == 2
                              ? std::get_if<gff3::ast::Feature*>(&doc->lines[1])
                              : nullptr;

    REQUIRE(feature);
    REQUIRE((*feature)->attributes.size() == 2);
    CHECK((*feature)->attributes[1]->key == "note%3Dkey");
    REQUIRE((*feature)->attributes[1]->values.size() == 1);
    CHECK((*feature)->attributes[1]->values[0] == "a%26b%3Dc");
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  unsigned native = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, c.name);
    const auto* domain = cursiv::ast_cast<gff3::ast::Document>(result.value);
    REQUIRE(domain);

    CHECK(result.cst().text() == source);
    if (!c.native.empty()) {
      ++native;
      CHECK(document_view(*domain) == cursiv::JsonValue::parse(c.native));
    }
    for (const auto& line : domain->lines) {
      if (const auto* f = std::get_if<gff3::ast::Feature*>(&line); f && *f) {
        for (const auto* attribute : (*f)->attributes) {
          std::string spelling(attribute->key);
          if (attribute->hasEquals) {
            spelling += '=';
            const auto raws = raw_values(*attribute);
            for (std::size_t i = 0; i < raws.size(); ++i) {
              if (i) spelling += ',';
              spelling += raws[i];
            }
          }
          CHECK(spelling == result.cst().text(attribute->cstNodeId));
        }
        if (c.name == "long-position") {
          CHECK((*f)->start == "0000000000000000000000001");
          CHECK((*f)->end == "99999999999999999999999999999999999");
        }
        if (c.name == "eight-columns") CHECK(!(*f)->hasAttributeColumn);
        if (c.name == "missing-attrs") CHECK((*f)->attributesMissing);
        if (c.name == "extra-columns") {
          REQUIRE((*f)->extra.size() == 2);
          CHECK((*f)->extra[1] == "unknown data");
        }
      }
    }
    if (c.name == "fasta") {
      REQUIRE(domain->fasta);
      CHECK(domain->fasta->marked);
      REQUIRE(domain->fasta->sequences.size() == 2);
      CHECK(domain->fasta->sequences[0]->description == "first record");
      CHECK(domain->fasta->sequences[0]->lines.size() == 2);
    }
    if (c.name == "bare-fasta") {
      REQUIRE(domain->fasta);
      CHECK(!domain->fasta->marked);
    }
    if (c.name == "fasta-leading-comment") {
      REQUIRE(domain->fasta);
      REQUIRE(domain->fasta->leadingComments.size() == 1);
      CHECK(domain->fasta->leadingComments[0] == ";before sequence");
    }
    auto validation = cursiv::test::validationHelper(language.language, source);
    // A case may name parents that it does not hold.
    std::erase_if(validation.diagnostics, [](const cursiv::Diagnostic& d) {
      return cursiv::dataCode(d) == cursiv::kLinkingError;
    });
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    if (!c.error.empty()) {
      CHECK(validation.diagnostics[0].code == c.error);
      CHECK(validation.diagnostics[0].range.begin <=
            validation.diagnostics[0].range.end);
      CHECK(validation.diagnostics[0].range.end <= source.size());
    }
    CHECK(domain->parent == nullptr);
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      const bool unvisited = seen.insert(&node).second;
      CHECK(unvisited);
      if (!unvisited) return;
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            CHECK(result.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    walk(walk, *domain);
    CHECK(seen.size() == result.nodes().size());
  }

  CHECK(native == 38);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("gff3_native_test");
}
