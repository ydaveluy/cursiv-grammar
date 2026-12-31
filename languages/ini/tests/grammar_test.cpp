#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "ini/CoreServices.hpp"
#include "ini/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ini::IniCoreServices, ini::IniSharedCoreServices,
                             ini::install_core_module>();

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/example/tox.ini";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  const auto inspect = [&](const std::string& source, auto check) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* document = parsed.template valueAs<ini::ast::Document>();
    REQUIRE(document);
    std::string spelling;
    for (const auto* line : document->lines) {
      CHECK(line->parent == document);
      spelling += ini::source_text(*line);
      spelling += line->ending;
    }
    CHECK(spelling == source);
    check(language.language.reader->read(*document), *document);
  };
  inspect("# comment\n [a]suffix]tail\n  key = value\n\nflag",
          [&](const auto&, const auto& d) {
            REQUIRE(d.lines.size() == 5);
            const auto* header =
                cursiv::ast_cast<ini::ast::SectionHeader>(d.lines[1]);
            const auto* option = cursiv::ast_cast<ini::ast::Option>(d.lines[2]);
            CHECK(cursiv::ast_cast<ini::ast::Comment>(d.lines[0]) &&
                  cursiv::ast_cast<ini::ast::Blank>(d.lines[3]));
            CHECK(header && header->name == "a]suffix" &&
                  header->suffix == "tail" && header->indentation == " ");
            CHECK(option && option->key == "key " && option->separator == "=" &&
                  option->value == " value" && option->indentation == "  ");
          });
  inspect(
      "root = 001\n[ service . name ]\nkey with spaces: bare "
      "value\nempty=\nflag\nquoted=\"text\"\ntruth=true\n",
      [&](const auto& r, const auto&) {
        REQUIRE(r.issues.empty() && r.sections.size() == 2);
        CHECK(r.sections[0].entries[0].value == "001");
        const auto& s = r.sections[1];
        REQUIRE(s.name == " service . name " && s.entries.size() == 5);
        CHECK(s.entries[0].key == "key with spaces" &&
              s.entries[0].value == "bare value");
        CHECK(s.entries[1].hasValue && s.entries[1].value.empty());
        CHECK(!s.entries[2].hasValue && s.entries[2].key == "flag");
        CHECK(s.entries[3].value == "\"text\"" && s.entries[4].value == "true");
      });
  inspect(
      "[main]\nx=first\n  second\n  [not a section]\n  embedded=value\n\n  "
      "last\n; ignored\nnext: value # literal ; literal\n",
      [&](const auto& r, const auto&) {
        CHECK(r.issues.empty() && r.sections.size() == 1);
        if (r.sections.size() != 1 || r.sections[0].entries.size() != 2) {
          CHECK(!"two grouped options");
          return;
        }
        CHECK(r.sections[0].entries[0].value ==
              "first\nsecond\n[not a section]\nembedded=value\n\nlast");
        CHECK(r.sections[0].entries[1].value == "value # literal ; literal");
      });
  inspect("x=\n  first\ny=last\n\n# trailing comment\n",
          [&](const auto& r, const auto&) {
            CHECK(r.sections[0].entries[0].value == "\nfirst");
            CHECK(r.sections[0].entries[1].value == "last");
          });
  inspect("  first=one\n  second=two\n   continuation\nthird=three\n",
          [&](const auto& r, const auto&) {
            CHECK(r.issues.empty() && r.sections[0].entries.size() == 3);
            CHECK(r.sections[0].entries[1].value == "two\ncontinuation");
          });
  inspect("[a]suffix\r\nx=one\r;y comment\n[b # c]\ny:two",
          [&](const auto& r, const auto& d) {
            CHECK(r.issues.empty() && r.sections.size() == 2 &&
                  r.sections[1].name == "b # c");
            CHECK(d.lines.size() == 5 && d.lines[0]->ending == "\r\n" &&
                  d.lines[1]->ending == "\r");
          });
  inspect("x=one\nx=two\n[a]\ny=1\n[a]\ny=2\n",
          [&](const auto& r, const auto&) {
            CHECK(r.sections.size() == 3 && r.sections[0].entries.size() == 2);
          });
  inspect("\u00a0x\u2003=\u2003value\u00a0\n\u00a0\u2003more\n",
          [&](const auto& r, const auto&) {
            CHECK(r.issues.empty() && r.sections[0].entries[0].key == "x" &&
                  r.sections[0].entries[0].value == "value\nmore");
          });
  const auto broken =
      cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/example/broken.ini");
  inspect(broken,
          [&](const auto& r, const auto&) { CHECK(r.issues.size() == 2); });
  inspect("", [&](const auto& r, const auto& d) {
    CHECK(r.sections.empty() && d.lines.empty());
  });
  const auto invalid =
      cursiv::test::validationHelper(language.language, broken);
  const auto valid = cursiv::test::validationHelper(
      language.language, "x=bare value\n  continuation\n");
  CHECK(invalid.diagnostics.size() == 2 && valid.diagnostics.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ini_grammar_test");
}
