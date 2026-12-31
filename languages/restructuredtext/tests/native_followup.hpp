#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "restructuredtext/CoreServices.hpp"
#include "restructuredtext/ast.hpp"
inline void rst_native_followup(
    const restructuredtext::RestructuredtextCoreServices& services) {
  namespace ast = restructuredtext::ast;
  for (const auto source : {"A\n=\n", "Hi\n--\n", "Hi\n--", "Hi\n~~~"}) {
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto* d = r.valueAs<ast::Document>();

    REQUIRE(d);
    REQUIRE(d->blocks.size() == 1);
    CHECK(std::holds_alternative<ast::Section*>(d->blocks[0]));
  }
  for (const auto source :
       {".. _site: https://example.org/\n", ".. _site: https://example.org/",
        ".. _`two words`: https://example.org/\n", ".. _place:\n",
        ".. __: https://example.org/\n"}) {
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto* d = r.valueAs<ast::Document>();
    const auto* t = d && d->blocks.size() == 1
                        ? std::get_if<ast::ExplicitTarget*>(&d->blocks[0])
                        : nullptr;

    REQUIRE(t);
    REQUIRE(*t);
    CHECK((*t)->parent == d);
    const auto* n = *t;
    if (std::string_view(source).find("__:") != std::string_view::npos) {
      REQUIRE(n->anonymous);
      CHECK(n->name.empty());
    } else
      REQUIRE(n->name == "site" || n->name == "two words" ||
              n->name == "place");
    CHECK(n->name == "place" || n->destination == "https://example.org/");
  }
  for (const auto source :
       {R"rst(\*text\*)rst", "before ` after", "See _target here."}) {
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto* d = r.valueAs<ast::Document>();
    const auto* p = d && d->blocks.size() == 1
                        ? std::get_if<ast::Paragraph*>(&d->blocks[0])
                        : nullptr;

    REQUIRE(p);
    REQUIRE(*p);
    for (const auto& s : (*p)->spans)
      CHECK(std::holds_alternative<std::string>(s));
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, "snake_case_\n");
    const auto* d = r.valueAs<ast::Document>();
    const auto* p = d && d->blocks.size() == 1
                        ? std::get_if<ast::Paragraph*>(&d->blocks[0])
                        : nullptr;
    const auto* ref = p && *p && (*p)->spans.size() == 1
                          ? std::get_if<ast::Reference*>(&(*p)->spans[0])
                          : nullptr;

    REQUIRE(ref);
    REQUIRE(*ref);
    CHECK((*ref)->name.refText == "snake_case");
  }
  const std::string source = "See _`my place` here.\n";
  const auto r =
      cursiv::test::expectCleanParse(*services.parser, source, source);
  const auto* d = r.valueAs<ast::Document>();
  const auto* p = d && d->blocks.size() == 1
                      ? std::get_if<ast::Paragraph*>(&d->blocks[0])
                      : nullptr;
  bool found = false;
  if (p && *p)
    for (const auto& s : (*p)->spans) {
      if (const auto* t = std::get_if<ast::HyperlinkTarget*>(&s);
          t && *t && (*t)->name == "my place")
        found = true;
    }

  REQUIRE(found);
  CHECK(r.cst().text() == source);
}
