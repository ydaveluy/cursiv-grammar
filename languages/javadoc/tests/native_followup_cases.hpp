#pragma once
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/workspace/Document.hpp"
#include "javadoc/Content.hpp"
#include "javadoc/ast.hpp"
namespace javadoc_native_followup {
template <class Language>
void run(const Language& language) {
  for (const auto bad : {"/** {@code */} */", "/** {@code { */ }} */",
                         "/** {@snippet :\n x /* comment */\n } */"}) {
    const auto result = language.language.parser->parse(bad, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto source : {"{@code */}", "/** {@code {x:{y}}} */",
                            "/** {@snippet file=\"Example.java\"} */"}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* doc = result.template valueAs<javadoc::ast::Documentation>();
    bool inlineTag = false;
    if (doc)
      for (const auto& item : doc->description) {
        if (const auto* tag = std::get_if<javadoc::ast::InlineTag*>(&item))
          inlineTag |=
              *tag && (*tag)->parent == doc && !(*tag)->content.empty();
      }
    CHECK(inlineTag);
  }
  for (const auto source :
       {"/** {@code x} a */\n", "/**\n * {@code x} a\n */\r\n\n", "/**/\n"}) {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = r.template valueAs<javadoc::ast::Documentation>();
    CHECK(doc && doc->wrapped && doc->tags.empty() &&
          doc->description.empty() == (std::string_view(source) == "/**/\n"));
  }
  struct Margin {
    std::string_view source;
    bool startsTag;
  };
  for (const auto m : {Margin{"/** text\f * @since next */", false},
                       Margin{"/** text\f @since next */", true},
                       Margin{"/** text\r\n \f  ** @since next */", true},
                       Margin{"/** \t* @since next */", true}}) {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, m.source);
    const auto* doc = r.template valueAs<javadoc::ast::Documentation>();
    CHECK(doc && m.startsTag
              ? doc->tags.size() == 1 && doc->tags[0]->name == "since"
              : doc->tags.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "/** {@code A\n \f  \n\t\f * B} */");
    const auto* doc = r.template valueAs<javadoc::ast::Documentation>();
    bool found = false;
    if (doc)
      for (const auto& item : doc->description)
        if (const auto* tag = std::get_if<javadoc::ast::InlineTag*>(&item))
          found |= *tag && javadoc::inline_content(**tag) == "A\n\n B";
    CHECK(found);
  }
  for (const auto source : {"/** {@link} */", "/** {@linkplain} */"}) {
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.document->parseResult.accepted &&
          !validation.document->parseResult.cst().recovered() &&
          validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code == "javadoc.missing-reference");
  }
}
}  // namespace javadoc_native_followup
