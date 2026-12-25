#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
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
    CHECK(name && name->value == "ex:");
    const auto* single = as<ast::RdfLiteral>(object(statement, 2));
    const auto* quoted = as<ast::RdfLiteral>(object(statement, 3));
    CHECK(single && single->value == "line\tvalue" && quoted &&
          quoted->value == "two\rwords");
    const auto* prefix = document && !document->statements.empty()
                             ? as<ast::PrefixDecl>(document->statements[0])
                             : nullptr;
    CHECK(prefix && prefix->prefix == "ex" && prefix->iri == "urn:ex:");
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
    CHECK(declaration && declaration->prefix == "𐀀" && subject &&
          subject->value == "𐀀:s");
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
      int errors;
    } cases[] = {
        {":s :p :o .", 3},
        {"ex:s ex:p ex:o . @prefix ex: <urn:ex:> .", 3},
        {"@PreFix ex: <urn:ex:> . ex:s ex:p True .", 2},
        {"<urn:s> .", 1},
        {"prefix : <urn:ex:> :s :p : . [] .", 0},
    };
    for (const auto& control : cases) {
      const std::string source = control.text;
      cursiv::Document document(cursiv::TextDocument::create(
          "memory:turtledoc", "turtledoc", 0, source));
      document.parseResult = parser->parse(source, cursiv::kNoCancel);
      CHECK(document.parseResult.accepted &&
            !document.parseResult.cst().recovered());
      if (!document.parseResult.value) continue;
      document.parseResult.value->parent = &document;
      int errors = 0;
      auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
      cursiv::ValidationAcceptor accept(sink, document, source);
      language.language.validator->checkDocument(
          *document.parseResult.valueAs<ast::Document>(), accept);
      CHECK(errors == control.errors);
    }
  }
}
}  // namespace audit_regressions
