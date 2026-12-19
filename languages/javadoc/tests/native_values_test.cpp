#include <algorithm>
#include <cstdio>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "javadoc/CoreServices.hpp"
int main() {
  const auto lang = cursiv::createLanguage<javadoc::JavadocCoreServices,
                                           javadoc::JavadocSharedCoreServices,
                                           javadoc::install_core_module>();
  bool ok = true;
  auto check = [&](bool yes, const char* id, const char* what) {
    if (!yes) {
      std::fprintf(stderr, "javadoc %s: %s\n", id, what);
      ok = false;
    }
  };
  for (const auto& c : cases) {
    const std::string_view source = c.source;
    auto parsed = lang.language.parser->parse(source, cursiv::kNoCancel);
    check((parsed.accepted && !parsed.cst().recovered()) == c.clean, c.name,
          "measured syntax result");
    check(parsed.cst().text() == source, c.name, "all source bytes");
    auto* doc = cursiv::ast_cast<javadoc::ast::Documentation>(parsed.value);
    check(doc, c.name, "Documentation root");
    if (!doc) continue;
    if (c.expected)
      check(audit::view(*doc).toJsonString({.pretty = false}) == c.expected,
            c.name, "tag order, raw captures, scalar values and delimiters");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      if (const auto* tag = cursiv::ast_cast<javadoc::ast::InlineTag>(&node)) {
        const auto raw = javadoc::raw_inline_content(*tag);
        const auto span = parsed.cst().text(tag->cstNodeId);
        const auto projected = std::string(tag->open) + std::string(tag->name) +
                               raw + std::string(tag->close);
        if (span != projected)
          std::fprintf(stderr,
                       "javadoc [%s] projection name=[%.*s] raw=[%s] "
                       "CST=[%.*s] projected=[%s] recovered=%d\n",
                       c.name, int(tag->name.size()), tag->name.data(),
                       raw.c_str(), int(span.size()), span.data(),
                       projected.c_str(), parsed.cst().recovered());
        check(source.find(raw) != source.npos && span == projected, c.name,
              "inline source retained exactly by the typed projection");
        if (c.clean)
          check(tag->open == "{@" && tag->close == "}", c.name,
                "clean inline punctuation was read from source");
        if (std::string_view(c.name) == "unclosed-inline")
          check(tag->open == "{@" && tag->close.empty() &&
                    parsed.cst().recovered(),
                c.name,
                "missing close stays absent in AST; recovery does not invent "
                "source");
      }
      lang.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     parsed.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *doc);
    check(owned && seen.size() == parsed.nodes().size(), c.name,
          "complete ownership and parents");
    const auto validation =
        cursiv::test::validationHelper(lang.language, std::string(source));
    std::vector<std::string> codes;
    for (const auto& d : validation.diagnostics) {
      // A check of the language states its code; a parse diagnostic carries
      // it in `data`.
      const std::string_view code = d.code && d.code->isString()
                                        ? std::string_view(d.code->string())
                                        : cursiv::dataCode(d);
      check(!code.empty() && d.range.begin <= d.range.end &&
                d.range.end <= source.size(),
            c.name, "precise bounded diagnostic");
      if (!code.empty()) codes.emplace_back(code);
    }
    std::sort(codes.begin(), codes.end());
    std::string actual;
    for (const auto& code : codes) {
      if (!actual.empty()) actual += ',';
      actual += code;
    }
    check(actual == c.errors, c.name, "runtime diagnostic codes/counts");
  }
  return ok ? 0 : 1;
}
