#pragma once

#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "sparql/CoreServices.hpp"
#include "sparql/ast.hpp"
#include "sparql/generated/Sparql/Module.hpp"

namespace audit_regressions {
namespace ast = sparql::ast;
template <class T>
const T* as(const cursiv::AstNode* p) {
  return cursiv::ast_cast<T>(p);
}
inline const ast::SelectQuery* select(const cursiv::ParseResult& result) {
  const auto* query = result.valueAs<ast::Query>();
  const auto* form =
      query ? std::get_if<ast::SelectQuery*>(&query->form) : nullptr;
  return form ? *form : nullptr;
}
inline const ast::Triple* first_triple(const ast::GroupGraphPattern* pattern) {
  if (!pattern) return nullptr;
  for (const auto& element : pattern->elements)
    if (const auto* triple = std::get_if<ast::Triple*>(&element))
      return *triple;
  return nullptr;
}
inline void run() {
  const auto services = cursiv::createLanguage<sparql::SparqlCoreServices,
                                               sparql::SparqlSharedCoreServices,
                                               sparql::install_core_module>();
  const auto& parser = services.language.parser;
  const auto read = [&](std::string_view source) {
    return cursiv::parseDocumentText(services.language, "file:///audit.rq",
                                     source, cursiv::kNoCancel);
  };

  {
    const std::string source = "#\nSELECT * WHERE {}";
    cursiv::test::expectCleanParse(*parser, source);
  }
  {
    const std::string source =
        R"SRC(PREFIX ex: <urn:ex:> SELECT * WHERE { <urn:\u03BB> ex:p "A\n\u0042\U0001F600"; ex:q ex: })SRC";
    const auto result = read(source);
    CHECK(result.accepted && !result.cst().recovered());
    const auto* form = select(result);
    const auto* triple = form ? first_triple(form->where) : nullptr;
    const auto* iri = triple ? as<ast::IriRef>(triple->subject) : nullptr;
    CHECK(iri && iri->value == "urn:λ");
    const auto* properties = triple ? triple->properties : nullptr;
    CHECK(properties && properties->items.size() == 2);
    if (properties && properties->items.size() == 2) {
      const auto* first = properties->items[0];
      const auto* literal = first && first->objects.size() == 1
                                ? as<ast::StringLit>(first->objects[0])
                                : nullptr;
      CHECK(literal && literal->value == "A\nB😀");
      const auto* second = properties->items[1];
      const auto* name = second && second->objects.size() == 1
                             ? as<ast::PrefixedTerm>(second->objects[0])
                             : nullptr;
      CHECK(name && name->prefix.refText == "ex:" && name->local.empty());
    }
    const auto* query = result.valueAs<ast::Query>();
    CHECK(query && query->prologue && query->prologue->prefixes.size() == 1 &&
          query->prologue->prefixes[0]->name == "ex:");
  }
  {
    const std::string source =
        R"SRC(SELECT ?\u0061 WHERE { ?\u0061 <urn:p> <urn:o> })SRC";
    const auto result = read(source);
    CHECK(result.accepted && !result.cst().recovered());
    const auto* form = select(result);
    const auto* var =
        form && form->vars.size() == 1 ? as<ast::Var>(form->vars[0]) : nullptr;
    CHECK(var && var->name == "a");
  }
  {
    const std::string source =
        "SELECT ?v (-?v AS ?minus) (TRUE AS ?truth) WHERE { ?v <urn:p> 1 }";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* form = select(result);
    CHECK(form && form->vars.size() == 3);
    if (form && form->vars.size() == 3) {
      const auto* minus = as<ast::Projection>(form->vars[1]);
      const auto* unary =
          minus ? as<ast::UnaryExpr>(minus->expression) : nullptr;
      CHECK(minus && minus->variable && minus->variable->name == "minus" &&
            unary && unary->op == "-" && as<ast::Var>(unary->operand));
      const auto* truth = as<ast::Projection>(form->vars[2]);
      const auto* boolean =
          truth ? as<ast::BoolLit>(truth->expression) : nullptr;
      CHECK(truth && truth->variable && truth->variable->name == "truth" &&
            boolean && boolean->value);
    }
  }
  {
    const std::string source =
        "ASK WHERE { [# comment\n] <urn:p> (# comment\n) }";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* query = result.valueAs<ast::Query>();
    const auto* ask =
        query ? std::get_if<ast::AskQuery*>(&query->form) : nullptr;
    const auto* triple = ask && *ask ? first_triple((*ask)->where) : nullptr;
    const auto* blank = triple ? as<ast::BlankNode>(triple->subject) : nullptr;
    CHECK(blank && blank->label.empty());
    const auto* property =
        triple && triple->properties && triple->properties->items.size() == 1
            ? triple->properties->items[0]
            : nullptr;
    CHECK(property && property->objects.size() == 1 &&
          as<ast::NilTerm>(property->objects[0]));
  }
  {
    const std::string source =
        "SELECT * WHERE {} LIMIT 18446744073709551616 "
        "OFFSET 999999999999999999999";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* form = select(result);
    CHECK(form && form->modifier &&
          form->modifier->limit == "18446744073709551616" &&
          form->modifier->offset == "999999999999999999999");
  }
  {
    const std::string source = "ASK WHERE { FILTER(1+2*3=7 && 2-1=1) }";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* query = result.valueAs<ast::Query>();
    const auto* ask =
        query ? std::get_if<ast::AskQuery*>(&query->form) : nullptr;
    const auto* filter =
        ask && *ask && (*ask)->where && (*ask)->where->elements.size() == 1
            ? std::get_if<ast::Filter*>(&(*ask)->where->elements[0])
            : nullptr;
    const auto* logical = filter && *filter
                              ? as<ast::BinaryExpr>((*filter)->constraint)
                              : nullptr;
    const auto* equal = logical ? as<ast::BinaryExpr>(logical->left) : nullptr;
    const auto* add = equal ? as<ast::BinaryExpr>(equal->left) : nullptr;
    const auto* multiply = add ? as<ast::BinaryExpr>(add->right) : nullptr;
    CHECK(logical && logical->op == ast::Operator::logical_and && equal &&
          equal->op == ast::Operator::equal && add &&
          add->op == ast::Operator::add && multiply &&
          multiply->op == ast::Operator::multiply);
  }
  {
    const auto language =
        cursiv::createLanguage<sparql::SparqlCoreServices,
                               sparql::SparqlSharedCoreServices,
                               sparql::install_core_module>();
    for (const std::string source :
         {"ASK { FILTER(REGEX(\"a\")) }", "ASK { FILTER(BOUND(1)) }",
          "ASK { FILTER(STR(1, 2)) }"}) {
      cursiv::Document document(
          cursiv::TextDocument::create("memory:builtin", "sparql", 0, source));
      document.parseResult = parser->parse(source, cursiv::kNoCancel);
      CHECK(document.parseResult.accepted &&
            !document.parseResult.cst().recovered());
      int errors = 0;
      auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
      cursiv::ValidationAcceptor accept(sink, document, source);
      const auto* query = document.parseResult.valueAs<ast::Query>();
      const auto* ask =
          query ? std::get_if<ast::AskQuery*>(&query->form) : nullptr;
      const ast::BuiltInCall* call = nullptr;
      if (ask && *ask && (*ask)->where && (*ask)->where->elements.size() == 1) {
        const auto* filter =
            std::get_if<ast::Filter*>(&(*ask)->where->elements[0]);
        if (filter && *filter)
          call = as<ast::BuiltInCall>((*filter)->constraint);
      }
      CHECK(call != nullptr);
      if (call) language.language.validator->checkBuiltInCall(*call, accept);
      CHECK(errors == 1);
    }
    const auto result = cursiv::test::validationHelper(
        language.language, "SELECT * WHERE { :s :p :o }");
    CHECK(result.diagnostics.size() == 3);
  }
  for (const auto source : {"ASK { <urn:bad iri> <urn:p> <urn:o> }",
                            "ASK { <urn:s> <urn:p> \"a\"@é }"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    cursiv::test::expectCleanParse(*parser,
                                   "ASK { <urn:s> <urn:p> \"a\"@en-US9 }");
  }
  {
    const auto language =
        cursiv::createLanguage<sparql::SparqlCoreServices,
                               sparql::SparqlSharedCoreServices,
                               sparql::install_core_module>();
    const std::string source = "PREFIX ex: <urn:a:> PREFIX ex: <urn:b:> ASK {}";
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:duplicate-prefix", "sparql", 0, source));
    document.parseResult = parser->parse(source, cursiv::kNoCancel);
    CHECK(document.parseResult.accepted &&
          !document.parseResult.cst().recovered());
    int duplicates = 0;
    auto sink = [&](cursiv::Diagnostic&& diagnostic) {
      if (diagnostic.code && *diagnostic.code == "sparql.prefix.duplicate")
        ++duplicates;
    };
    cursiv::ValidationAcceptor accept(sink, document, source);
    if (const auto* query = document.parseResult.valueAs<ast::Query>())
      language.language.validator->checkPrefixesUnique(*query->prologue,
                                                       accept);
    CHECK(duplicates == 1);
  }
  for (const char* source :
       {"ASK { FILTER BOUND(?x) }", "ASK { FILTER BOUND( # var\n $x ) }",
        R"(ASK { FILTER BOUND(\u003Fx) })",
        "ASK { _:x ?p ?o . FILTER(?o) _:x ?q ?k }",
        "ASK { [] ?p ?o OPTIONAL { [] ?q ?k } }",
        "ASK { _:x ?p ?o OPTIONAL { _:y ?q ?k } }",
        "CONSTRUCT { _:x ?p ?o } WHERE { _:x ?p ?o }"})
    CHECK(cursiv::test::validationHelper(services.language, source)
              .diagnostics.empty());
  const auto invalid = [&](const char* source, std::string_view expected) {
    const auto result =
        cursiv::test::validationHelper(services.language, source);
    REQUIRE(result.diagnostics.size() == 1);
    const auto& code = result.diagnostics.front().code;
    CHECK(code && code->isString() && code->string() == expected);
  };
  invalid("ASK { FILTER BOUND((?x)) }", "sparql.bound.variable");
  for (const char* source :
       {"ASK { _:x ?p ?o OPTIONAL { _:x ?q ?k } }",
        R"(ASK { \u005F:x ?s ?p OPTIONAL { \u005F:x ?q ?k } })",
        "ASK { _:x ?p ?o GRAPH ?g { ?a ?b ?c } _:x ?q ?k }",
        "ASK { { _:x ?p ?o } UNION { _:x ?q ?k } }",
        "ASK { ?s ?p [ ?q (_:x) ] . { _:x ?q ?k } }"})
    invalid(source, "sparql.blank-node.scope");
}
}  // namespace audit_regressions
