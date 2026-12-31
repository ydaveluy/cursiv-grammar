#pragma once
#include <initializer_list>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "xml/CoreServices.hpp"
#include "xml/ast.hpp"
#include "xml/generated/Xml/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = xml::generated::Xml::createParser();

  namespace ast = xml::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "<!DOCTYPE é [<!ENTITY a \"x>y\">]><é>&a;</é>");

  const auto* dtd_doc = r.valueAs<ast::Document>();
  CHECK(dtd_doc && dtd_doc->doctypes.size() == 1 &&
        dtd_doc->doctypes[0] == "<!DOCTYPE é [<!ENTITY a \"x>y\">]>");

  // Processing instructions in the internal subset are opaque, including
  // brackets, quotes and '>' that do not end their surrounding DOCTYPE.
  for (const char* source :
       {"<!DOCTYPE a [<?p ] >?> <!ENTITY q \"abc\">]><a/>",
        "<!DOCTYPE a [<?p [ ] > '\" ?> <!ELEMENT a ANY>]><a/>",
        "<!DOCTYPE a [<!-- ] > --><?p ] >?><!ELEMENT a ANY>]><a/>",
        "\xEF\xBB\xBF<a/>", "\xEF\xBB\xBF<?xml version=\"1.0\"?><a/>"}) {
    auto doc_result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* doc = doc_result.valueAs<ast::Document>();
    CHECK(doc && doc->root && doc->root->name == "a" &&
          doc->root->children.empty());
  }

  // Text inside elements remains source text, including whitespace-only
  // children; a BOM there is content rather than document trivia.
  auto mixed_result =
      parser->parse("<a> \t<b/>\xEF\xBB\xBF </a>", cursiv::kNoCancel);
  const auto* mixed = mixed_result.valueAs<ast::Document>();
  bool mixed_ok = mixed_result.accepted && !mixed_result.cst().recovered() &&
                  mixed_result.diagnostics.empty() && mixed && mixed->root &&
                  mixed->root->children.size() == 3;
  if (mixed_ok) {
    const auto& children = mixed->root->children;
    const auto* left = std::get_if<std::string_view>(&children[0]);
    auto* const* element = std::get_if<ast::Element*>(&children[1]);
    const auto* right = std::get_if<std::string_view>(&children[2]);
    mixed_ok = left && *left == " \t" && element && *element &&
               (*element)->name == "b" && right && *right == "\xEF\xBB\xBF ";
  }
  CHECK(mixed_ok);

  for (const char* source :
       {"<a x='&amp;&#65;&#x41;' y=\"a&amp;b\"/>",
        "<a>&#x1FFFE;&#x10FFFF;&#0000000000000000000065;</a>",
        "<a><![CDATA[&#0;]]></a>", "<!DOCTYPE a SYSTEM 'a>b'><a/>",
        "<!DOCTYPE a PUBLIC '-//Example//DTD Test//EN' 'test.dtd'><a/>",
        "<?p?><a><!--a-b--><?xml-stylesheet href='x'?><![CDATA[]]>x]]</a>",
        "<?xml version='1.0' encoding='UTF-8' standalone='no'?><a />"}) {
    cursiv::test::expectCleanParse(*parser, source, source);
  }
  for (const char* source :
       {"< a/>", "<a></ a>", "<a x='1'y='2'/>", "<a x='&broken'/>",
        "<a x='a&b'/>", "<a>]]></a>", "<!--a--b--><a/>", "<!--a---><a/>",
        "<?XML?><a/>", "<?\?><a/>", "<?1p?><a/>", "<?xml?><a/>",
        " <?xml version='1.0'?><a/>",
        "<?xml version='1.0'encoding='UTF-8'?><a/>"}) {
    const auto invalid = parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
  for (const std::string_view source : std::initializer_list<std::string_view>{
           std::string_view{"<a>&#0;</a>"}, "<a>&#xD800;</a>",
           "<a>&#xFFFE;</a>", "<a>&#x110000;</a>", "<a x='&#0;'/>",
           "<a>\x01</a>", "<a x='\x0b'/>", "<?pi \x01?><a/>",
           "<!BAD thing><a/>", "<!DOCTYPE a foo><a/>",
           "<!DOCTYPE a><!DOCTYPE a><a/>", std::string_view{"<a>\0</a>", 8},
           std::string_view{"<!--\0--><a/>", 12},
           std::string_view{"<a><![CDATA[\0]]></a>", 20}}) {
    const auto invalid = parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }

  const auto language =
      cursiv::createLanguage<xml::XmlCoreServices, xml::XmlSharedCoreServices,
                             xml::install_core_module>();
  for (const auto& [source, code] :
       {std::pair{"<a x='1' x='2'/>", "xml.duplicate-attribute"},
        {"<?xml encoding='UTF-8'?><a/>", "xml.declaration-order"},
        {"<?xml version='1.0' version='1.0'?><a/>", "xml.declaration-order"},
        {"<?xml version='1.0' standalone='maybe'?><a/>",
         "xml.declaration-value"},
        {"<?xml version='1.0' encoding='8bit'?><a/>", "xml.declaration-value"},
        {"<a><b>&unknown;</b></a>", "xml.undeclared-entity"},
        {"<a x='&unknown;'/>", "xml.undeclared-entity"},
        {"<!DOCTYPE a [<!ENTITY e SYSTEM 'external'>]><a x='&e;'/>",
         "xml.external-attribute"},
        {"<!DOCTYPE a SYSTEM 'doc' [<!ENTITY e PUBLIC 'id' 'external'>]>"
         "<a x='&e;'/>", "xml.external-attribute"},
        {"<!DOCTYPE a [<!ENTITY e SYSTEM 'external'><!ENTITY e 'local'>]>"
         "<a x='&e;'/>", "xml.external-attribute"},
        {"<!DOCTYPE a [<!ENTITY e SYSTEM 'file' NDATA data>]><a>&e;</a>",
         "xml.unparsed-entity"},
        {"<!DOCTYPE a [<!ENTITY e PUBLIC 'id' 'file' NDATA data>]>"
         "<a x='&e;'/>", "xml.unparsed-entity"},
        {"<!DOCTYPE a [<!-- <!ENTITY fake 'x'> -->]><a>&fake;</a>",
         "xml.undeclared-entity"},
        {"<?xml version='1.0' standalone='yes'?><!DOCTYPE a SYSTEM "
         "'local.dtd'><a>&unknown;</a>",
         "xml.undeclared-entity"}}) {
    const auto document = language.shared->documentFactory->fromString(
        source, "file:///audit.xml", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    bool found = false;
    for (const auto& diagnostic : diagnostics)
      found |= diagnostic.code && diagnostic.code->isString() &&
               diagnostic.code->string() == code;
    CHECK(found);
  }
  for (const char* source :
       {"<a x='&amp;'>&lt;<![CDATA[&unknown;]]></a>",
        "<!DOCTYPE a [<!ENTITY é 'ok'>]><a x='&é;'>&é;</a>",
        "<!DOCTYPE a [<!ENTITY e 'local'><!ENTITY e SYSTEM 'external'>]>"
        "<a x='&e;'/>",
        "<!DOCTYPE a [<!ENTITY e SYSTEM 'file NDATA data'>]><a>&e;</a>",
        "<!DOCTYPE a [<!ENTITY e SYSTEM 'file' NDATA data>]>"
        "<a><![CDATA[&e;]]></a>",
        "<!DOCTYPE a SYSTEM 'local.dtd'><a>&possiblyExternal;</a>",
        "<!DOCTYPE a [<!ENTITY % defs SYSTEM "
        "'local.dtd'>%defs;]><a>&possiblyExternal;</a>"}) {
    const auto document = language.shared->documentFactory->fromString(
        source, "file:///audit.xml", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    CHECK(document->parseResult.accepted &&
          !document->parseResult.cst().recovered() &&
          document->parseResult.diagnostics.empty() && diagnostics.empty());
  }
}
}  // namespace audit_regressions
