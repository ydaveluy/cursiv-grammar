#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "turtledoc/CoreServices.hpp"
#include "turtledoc/ast.hpp"
#include "turtledoc/generated/TurtleDoc/Module.hpp"

namespace audit_regressions {
namespace ast = turtledoc::ast;
template <class T>
const T* as(const cursiv::AstNode* node) {
  return cursiv::ast_cast<T>(node);
}
inline const ast::Triples* triple(const ast::Document* document,
                                  std::size_t index) {
  return document && index < document->statements.size()
             ? as<ast::Triples>(document->statements[index])
             : nullptr;
}
inline const ast::Term* object(const ast::Triples* triples, std::size_t index) {
  const auto* properties = triples ? triples->properties : nullptr;
  if (!properties || index >= properties->items.size()) return nullptr;
  const auto* property = properties->items[index];
  return property && property->objects.size() == 1 ? property->objects[0]
                                                   : nullptr;
}
inline void run() {
  const auto parser = turtledoc::generated::TurtleDoc::createParser();

  {
    const std::string source = R"SRC(@prefix ex: <urn:ex:> .
<urn:\u03BB> ex:p "A\n\u0042\U0001F600"; ex:q ex:;
ex:r '''line\tvalue'''; ex:t """two\rwords""" .)SRC";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* document = result.valueAs<ast::Document>();
    const auto* statement = triple(document, 1);
    const auto* iri = statement ? as<ast::IriRef>(statement->subject) : nullptr;
    CHECK(iri && iri->value == "urn:λ");
    const auto* literal = as<ast::RdfLiteral>(object(statement, 0));
    CHECK(literal && literal->value == "A\nB😀");
    const auto* name = as<ast::PrefixedTerm>(object(statement, 1));
    CHECK(name && name->prefix.refText == "ex:" && name->local.empty());
    const auto* single = as<ast::RdfLiteral>(object(statement, 2));
    const auto* quoted = as<ast::RdfLiteral>(object(statement, 3));
    CHECK(single && single->value == "line\tvalue" && quoted &&
          quoted->value == "two\rwords");
    const auto* prefix = document && !document->statements.empty()
                             ? as<ast::PrefixDecl>(document->statements[0])
                             : nullptr;
    CHECK(prefix && prefix->name == "ex:" && prefix->iri == "urn:ex:");
  }
  {
    const std::string source = "[# comment\n] <urn:p> (# comment\n) . [] .";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* document = result.valueAs<ast::Document>();
    const auto* first = triple(document, 0);
    const auto* blank = first ? as<ast::BlankNode>(first->subject) : nullptr;
    const auto* collection = as<ast::Collection>(object(first, 0));
    CHECK(blank && blank->label.empty() && collection &&
          collection->items.empty());
    const auto* empty = triple(document, 1);
    CHECK(empty && as<ast::BlankNode>(empty->subject) && !empty->properties);
  }
  {
    const std::string source =
        "prefix 𐀀: <urn:ex:>\nbase <urn:base:>\n"
        "𐀀:s 𐀀:p 𐀀:o .";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* document = result.valueAs<ast::Document>();
    const auto* declaration =
        document && !document->statements.empty()
            ? as<ast::SparqlPrefixDecl>(document->statements[0])
            : nullptr;
    const auto* statement = triple(document, 2);
    const auto* subject =
        statement ? as<ast::PrefixedTerm>(statement->subject) : nullptr;
    CHECK(declaration && declaration->name == "𐀀:" && subject &&
          subject->local == "s");
  }
  {
    const std::string source =
        "<urn:s> <urn:p> 18446744073709551616;"
        "<urn:q> true; <urn:r> false .";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* statement = triple(result.valueAs<ast::Document>(), 0);
    const auto* number = as<ast::NumberLit>(object(statement, 0));
    const auto* yes = as<ast::BoolLit>(object(statement, 1));
    const auto* no = as<ast::BoolLit>(object(statement, 2));
    CHECK(number && number->text == "18446744073709551616" && yes &&
          yes->value && no && !no->value);
  }
  {
    const auto language =
        cursiv::createLanguage<turtledoc::TurtleDocCoreServices,
                               turtledoc::TurtleDocSharedCoreServices,
                               turtledoc::install_core_module>();
    const struct {
      const char* text;
      std::size_t errors;
    } cases[] = {
        {":s :p :o .", 3},
        {"ex:s ex:p ex:o . @prefix ex: <urn:ex:> .", 3},
        {"@PreFix ex: <urn:ex:> . ex:s ex:p True .", 2},
        {"<urn:s> .", 1},
        {R"(<urn:s> <urn:p> <urn:\u0020> .)", 1},
        {R"(@prefix ex: <urn:\u003E> .)", 1},
        {R"(@base <http://example.org/\u007F> .)", 1},
        {R"(BASE <http://example.org/a#b#c>)", 1},
        {R"(PREFIX ex: <urn:a%2>)", 1},
        {R"(<urn:s> <urn:p> "a"^^<urn:x%GG> .)", 1},
        {R"(<urn:s> <urn:p> <urn:a[b]> .)", 1},
        {R"(<urn:s> <urn:p> <http://[\u0020]/> .)", 1},
        {R"(<urn:s> <urn:p> <http://[::1]extra/> .)", 1},
        {R"(<urn:s> <urn:p> <path//[::1]> .)", 1},
        {R"(<urn:s> <urn:p> <http://user@[::1]:90/a> .)", 0},
        {R"(<urn:s> <urn:p> <urn:\u009F> .)", 1},
        {R"(<urn:s> <urn:p> <urn:\u00A0> .)", 0},
        {R"(<urn:s> <urn:p> "\u0020", <urn:x\u00252F>, <urn:x%20> .)", 0},
        {R"(<http://[::1]:8080/a#b> <urn:p> <//[::1]/a> .)", 0},
        {R"(<urn:s> <urn:p> "x"@en-3 .)", 1},
        {R"(<urn:s> <urn:p> "x"@en-x .)", 1},
        {R"(<urn:s> <urn:p> "x"@en-US-UK .)", 1},
        {R"(<urn:s> <urn:p> "x"@i-unknown .)", 1},
        {R"(<urn:s> <urn:p> "x"@en-123456789 .)", 1},
        {R"(<urn:s> <urn:p> <urn:\uFDD0> .)", 1},
        {R"(<urn:s> <urn:p> <urn:\U0001FFFF> .)", 1},
        {R"(<urn:s> <urn:p> <urn:\U000E0000> .)", 1},
        {R"(<urn:s> <urn:p> <urn:\uE000> .)", 1},
        {R"(<urn:s> <urn:p> <urn:a?x#\uE000> .)", 1},
        {R"(<urn:s> <urn:p> <1foo:bar> .)", 1},
        {R"(<urn:s> <urn:p> <a_b:foo> .)", 1},
        {R"(<urn:s> <urn:p> <:foo> .)", 1},
        {R"(<urn:s> <urn:p> <//example.org:x/a> .)", 1},
        {R"(<urn:s> <urn:p> <http://user@name@example.org/a> .)", 1},
        {R"(<urn:s> <urn:p> <http://[::1]:abc/> .)", 1},
        {R"(<urn:s> <urn:p> <http://[invalid]/> .)", 1},
        {R"(<urn:s> <urn:p> <http://[1::2::3]/> .)", 1},
        {R"(<urn:s> <urn:p> <http://[::ffff:192.0.2.256]/> .)", 1},
        {R"(<urn:s> <urn:p> <http://[::ffff:192.0.2.255]/> .)", 0},
        {R"(<urn:s> <urn:p> <http://[v1.a:b]/> .)", 0},
        {R"(<urn:s> <urn:p> "x"@x-a-1, "x"@i-Klingon, "x"@en-GB-oed .)", 0},
        {R"(<urn:s> <urn:p> "x"@zh-Hans-CN, "x"@es-419, "x"@de-CH-1901 .)", 0},
        {R"(<urn:s> <urn:p> "x"@en-3-ab, "x"@en-u-ca-gregory .)", 0},
        {R"(<urn:s> <urn:p> <urn:a?\uE000>, <urn:a?\U000F0000> .)", 0},
        {R"(<urn:s> <urn:p> <./foo:bar>, <urn:a:b>, <a+b.c-d:1> .)", 0},
        {R"(<urn:s> <urn:p> <http://user:pw@example.org:8080/a> .)", 0},
        {R"(@prefix ex: <urn:test:> . ex:s ex:p ex:a\%2F, ex:a%20, ex:100\%25mark .)", 0},
        // Behind a relative prefix, a `:` in a name ends no scheme.
        {R"(@prefix : <> . :a_b\-c:d :p :o .)", 0},
        {R"(<urn:s> <urn:p> <urn:\uFFF0>, <urn:\uFFEF> .)", 1},
        {"prefix : <urn:ex:> :s :p : . [] .", 0},
    };
    for (const auto& control : cases) {
      const auto result =
          cursiv::test::validationHelper(language.language, control.text);
      const auto& parsed = result.document->parseResult;
      CHECK(parsed.accepted && !parsed.cst().recovered());
      CHECK(result.diagnostics.size() == control.errors);
    }
    for (const char* source :
         {R"(@prefix ex: <urn:test:> . ex:s ex:p ex:\% .)",
          R"(@prefix ex: <urn:test:> . ex:s ex:p ex:a\%2 .)",
          R"(@prefix ex: <urn:test:> . ex:s ex:p ex:a\%2g .)",
          R"(@prefix ex: <urn:test:> . ex:s ex:p ex:100\%mark .)",
          R"(@prefix ex: <urn:test:> . ex:s ex:p ex:a\#b\#c .)"}) {
      const auto result =
          cursiv::test::validationHelper(language.language, source);
      const auto& parsed = result.document->parseResult;
      CHECK(parsed.accepted && !parsed.cst().recovered());
      REQUIRE(result.diagnostics.size() == 1);
      const auto& diagnostic = result.diagnostics.front();
      CHECK(diagnostic.severity == cursiv::DiagnosticSeverity::Error);
      CHECK(diagnostic.code == "turtledoc.expanded-iri");
    }
  }
}
}  // namespace audit_regressions
