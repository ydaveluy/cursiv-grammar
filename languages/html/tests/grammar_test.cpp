// The smoke test of the language: every file under example/ parses clean
// and builds a Document. The exit code is the verdict.

#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "html/CoreServices.hpp"
#include "html/ast.hpp"
#include "raw_text_regressions.hpp"

namespace {

constexpr const char* kExamples[] = {
    CURSIV_EXAMPLE_DIR "/example/abc.com.html",
    CURSIV_EXAMPLE_DIR "/example/freebsd.html",
    CURSIV_EXAMPLE_DIR "/example/gnu.html",
    CURSIV_EXAMPLE_DIR "/example/html4.html",
    CURSIV_EXAMPLE_DIR "/example/nbc.com.html",
    CURSIV_EXAMPLE_DIR "/example/script1.html",
    CURSIV_EXAMPLE_DIR "/example/style1.html",
    CURSIV_EXAMPLE_DIR "/example/wikipedia.html",
    CURSIV_TEST_DIR "/custom-constructs.html",
};

// custom-constructs.html is the only example exercising a scriptlet, a
// tag/attribute name outside ASCII, and a CDATA section outside <script>.
void check_custom_constructs(const html::ast::Document& doc) {
  CHECK(!doc.doctypes.empty());

  int scriptlets = 0;
  bool sawUnicodeElement = false;
  for (const auto& item : doc.content) {
    if (const auto* const* el = std::get_if<html::ast::Element*>(&item);
        el != nullptr && *el != nullptr && (*el)->name == "html") {
      for (const auto& inner : (*el)->content) {
        if (std::holds_alternative<html::ast::Scriptlet*>(inner)) ++scriptlets;
        const auto* const* body = std::get_if<html::ast::Element*>(&inner);
        if (body == nullptr || *body == nullptr || (*body)->name != "body")
          continue;
        for (const auto& child : (*body)->content) {
          const auto* const* childEl = std::get_if<html::ast::Element*>(&child);
          if (childEl == nullptr || *childEl == nullptr) continue;
          const html::ast::Element& e = **childEl;
          if (e.name == "書籍") {
            sawUnicodeElement = true;
            CHECK(e.attributes.size() == 2 && e.attributes[0]->name == "版·号");
          }
          if (e.name == "data") {
            bool sawCdata = false;
            for (const auto& c : e.content)
              if (std::holds_alternative<html::ast::CData*>(c)) sawCdata = true;
            CHECK(sawCdata);
          }
        }
      }
    }
  }
  CHECK(scriptlets == 2);
  CHECK(sawUnicodeElement);
}

void the_examples_parse() {
  {
    const auto language = cursiv::createLanguage<html::HtmlCoreServices,
                                                 html::HtmlSharedCoreServices,
                                                 html::install_core_module>();
    const auto duplicate = cursiv::test::validationHelper(
        language.language, "<!DOCTYPE html><!DOCTYPE html><br>");
    const auto duplicate_xml = cursiv::test::validationHelper(
        language.language, "<?xml version='1.0'?><?xml version='1.1'?><br>");
    REQUIRE(duplicate.diagnostics.size() == 1);
    CHECK(duplicate_xml.diagnostics.size() == 1);
  }
  {
    const auto audit_language =
        cursiv::createLanguage<html::HtmlCoreServices,
                               html::HtmlSharedCoreServices,
                               html::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "<DIV>x</div><BR>");

    const auto valid = cursiv::test::validationHelper(audit_language.language,
                                                      "<DIV>x</div><BR>");
    const auto mismatch = cursiv::test::validationHelper(
        audit_language.language, "<DIV>x</span>");
    CHECK(valid.diagnostics.empty());
    CHECK(mismatch.diagnostics.size() == 1);
  }

  const auto language = cursiv::createLanguage<html::HtmlCoreServices,
                                               html::HtmlSharedCoreServices,
                                               html::install_core_module>();

  for (const char* path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<html::ast::Document>();
    REQUIRE(root != nullptr);

    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    const std::string_view file(path);
    if (file.ends_with("custom-constructs.html")) {
      check_custom_constructs(*root);
      REQUIRE(validation.diagnostics.size() == 1);
      const auto& issue = validation.diagnostics.front();
      CHECK(issue.severity == cursiv::DiagnosticSeverity::Error);
      CHECK(issue.code && *issue.code == "html.tag-name");
    } else if (file.ends_with("nbc.com.html")) {
      // The archived page omits the space before ten class attributes.
      REQUIRE(validation.diagnostics.size() == 10);
      for (const auto& issue : validation.diagnostics) {
        CHECK(issue.severity == cursiv::DiagnosticSeverity::Error);
        CHECK(issue.code && *issue.code == "html.attribute-separator");
        const auto [begin, end] = issue.range;
        CHECK(begin > 0 && text.at(begin - 1) == '"');
        CHECK(std::string_view(text).substr(begin, end - begin) == "class");
      }
    } else {
      CHECK(validation.diagnostics.empty());
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  html_raw_text_regressions::run();
  the_examples_parse();
  return cursiv::test::report("html_grammar_test");
}
