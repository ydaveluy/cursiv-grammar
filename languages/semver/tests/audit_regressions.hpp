#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "semver/CoreServices.hpp"
#include "semver/ast.hpp"
#include "semver/generated/Semver/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = semver::generated::Semver::createParser();

  namespace ast = semver::ast;

  auto r = cursiv::test::expectCleanParse(
      *parser, "18446744073709551616.0.0-alpha3.001+build-42.0");

  auto* v = as<ast::Semver>(r.value);
  CHECK(v && v->core && v->core->major == "18446744073709551616");
  CHECK(v && v->preRelease && v->preRelease->identifiers.size() == 2 &&
        v->preRelease->identifiers[0] == "alpha3" &&
        v->preRelease->identifiers[1] == "001");
  CHECK(v && v->build && v->build->identifiers.size() == 2 &&
        v->build->identifiers[0] == "build-42");

  {
    auto language = cursiv::createLanguage<semver::SemverCoreServices,
                                           semver::SemverSharedCoreServices,
                                           semver::install_core_module>();
    const std::string input = "01.2.3-01";
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:test", "semver", 0, input));
    doc.parseResult = parser->parse(input, cursiv::kNoCancel);
    CHECK(doc.parseResult.accepted && !doc.parseResult.cst().recovered());
    int errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, input);
    if (doc.parseResult.value)
      language.language.validator->checkVersion(
          *as<ast::Semver>(doc.parseResult.value), accept);
    CHECK(errors == 2);
  }
}
}  // namespace audit_regressions
