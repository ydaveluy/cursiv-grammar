#pragma once
#include <cmath>
#include <functional>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "newick/CoreServices.hpp"
#include "newick/LengthValue.hpp"
#include "newick/generated/Newick/Module.hpp"
namespace code_audit {
namespace ast = newick::ast;
inline void run() {
  auto language = cursiv::createLanguage<newick::NewickCoreServices,
                                         newick::NewickSharedCoreServices,
                                         newick::install_core_module>();

  const auto visit = [&](const ast::Clade* root, auto&& callback) {
    std::function<void(const ast::Clade*)> walk = [&](const auto* n) {
      if (!n) return;
      callback(*n);
      for (const auto* c : n->children) {
        CHECK(c->parent == n);
        walk(c);
      }
    };
    walk(root);
  };
  const auto parse = [&](std::string_view source) {
    auto r = cursiv::test::expectCleanParse(*language.language.parser, source);

    visit(r.valueAs<ast::Forest>()->trees[0], [&](const auto& n) {
      if (n.length) CHECK(newick::length_value(*n.length).has_value());
    });
    return r;
  };
  const char* const cases[] = {
      R"nwk((,,(,));
)nwk",
      R"nwk((O'Brien,'x''y');
)nwk",
      R"nwk(('',A)'';
)nwk",
      R"nwk(();
)nwk",
      R"nwk((A[discard]B,C);
)nwk",
      R"nwk((A:1[x].2e[foo]+3,B:2);
)nwk",
      R"nwk((:1.5 A,:2 B):3 root;
)nwk",
      R"nwk((A[a[b]c]B,C);
)nwk",
      R"nwk((A:Inf,B:-Infinity,C:NaN);
)nwk",
      R"nwk((A:+1.,B:+.5e+2);
)nwk",
      R"nwk((A:'1.5',B:'1_000');
)nwk",
      R"nwk((A:1e1000,B:1e-1000);
)nwk",
      R"nwk([&R](A[&rate=1]:.1,B)[root];
)nwk",
      R"nwk(('[]_''':.1,名字:+2.5e+5);
)nwk",
  };
  for (const char* source : cases) {
    const auto r = parse(source);
    CHECK(r.valueAs<ast::Forest>());
  }
  {
    const auto r = parse("(A[a[b]c]B:1[x].2e[y]+3,'x''y':+2)root;");
    const auto* n = r.valueAs<ast::Forest>()->trees[0];
    CHECK(n && n->children.size() == 2);
    if (n && n->children.size() == 2) {
      CHECK(n->hasName && n->name == "root" && n->children[0]->name == "AB" &&
            n->children[0]->length == "1.2e+3" &&
            n->children[1]->name == "x'y" && n->children[1]->length == "+2");
    }
  }
  {
    const auto r = parse("('',)'';");
    const auto* n = r.valueAs<ast::Forest>()->trees[0];
    CHECK(n && n->hasName && n->name.empty() && n->children.size() == 2);
    if (n && n->children.size() == 2) {
      CHECK(n->children[0]->hasName && n->children[0]->name.empty() &&
            !n->children[1]->hasName);
    }
  }
  {
    const auto r = parse("(A:1e1000,B:1e-1000,C:NaN,D:'1_000');");
    const auto* n = r.valueAs<ast::Forest>()->trees[0];
    CHECK(n && n->children.size() == 4);
    if (n && n->children.size() == 4) {
      CHECK(n->children[0]->length == "1e1000" &&
            std::isinf(*newick::length_value(*n->children[0]->length)) &&
            *newick::length_value(*n->children[1]->length) == 0 &&
            std::isnan(*newick::length_value(*n->children[2]->length)) &&
            *newick::length_value(*n->children[3]->length) == 1000);
    }
  }
  const std::string invalid =
      "(A:abc,B:1e+,C:'',D:'nan(payload)',E:0x10,F:1__0,"
      "G:+-1,H:+-Inf,I:'+-NaN',J:-+1);";
  for (const auto* text : {"-0", "-1e-1000"}) {
    const auto value = newick::length_value(text);
    CHECK(value && *value == 0 && std::signbit(*value));
  }
  const auto overflow = newick::length_value("-1e1000");
  CHECK(overflow && std::isinf(*overflow) && *overflow < 0);
  cursiv::Document doc(
      cursiv::TextDocument::create("memory:newick", "newick", 0, invalid));
  doc.parseResult = language.language.parser->parse(invalid, cursiv::kNoCancel);
  CHECK(doc.parseResult.accepted && !doc.parseResult.cst().recovered() &&
        doc.parseResult.diagnostics.empty());
  unsigned errors = 0;
  auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
  cursiv::ValidationAcceptor accept(sink, doc, invalid);
  visit(doc.parseResult.valueAs<ast::Forest>()->trees[0], [&](const auto& n) {
    language.language.validator->checkClade(n, accept);
  });
  CHECK(errors == 10);
}
}  // namespace code_audit
