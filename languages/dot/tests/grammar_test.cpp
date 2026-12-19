// The smoke test of the language: parse every sample under example/ and
// check each one built a clean Graph.

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "dot/CoreServices.hpp"
#include "dot/ast.hpp"

namespace {

int fail(const char* what) {
  std::fprintf(stderr, "dot: %s\n", what);
  return 1;
}

bool parse_one(const cursiv::CoreLanguage<dot::DotCoreServices,
                                          dot::DotSharedCoreServices>& language,
               const char* path) {
  std::ifstream file(path);
  if (!file) {
    std::fprintf(stderr, "dot: %s is not readable\n", path);
    return false;
  }
  const std::string text((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());

  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  if (result.cst().recovered()) {
    std::fprintf(stderr, "dot: %s did not parse clean\n", path);
    return false;
  }
  if (!result.diagnostics.empty()) {
    std::fprintf(stderr, "dot: %s carries diagnostics\n", path);
    return false;
  }

  const cursiv::AstNode* const root = result.value;
  if (root == nullptr || root->type != &cursiv::kAstTypeTag<dot::ast::Graph>) {
    std::fprintf(stderr, "dot: %s did not build a Graph\n", path);
    return false;
  }
  return true;
}

}  // namespace

int main() {
  const auto language =
      cursiv::createLanguage<dot::DotCoreServices, dot::DotSharedCoreServices,
                             dot::install_core_module>();
  {
    const std::string source = R"DOT(digraph {
      a [label=<<B>x</B>>];
      b [label="<B>x</B>"];
      c [label=<one> + <two>];
      label=<<I>title</I>>;
    })DOT";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty())
      return fail("native HTML attribute fixture does not parse clean");
    bool html = false, ordinary = false, concatenated = false,
         assignment = false;
    for (const auto* node : result.nodes()) {
      if (const auto* attr = cursiv::ast_cast<dot::ast::AttrPair>(node)) {
        if (attr->value && *attr->value == "<B>x</B>") {
          html |= attr->valueIsHtml;
          ordinary |= !attr->valueIsHtml;
        }
        concatenated |=
            attr->value && *attr->value == "onetwo" && !attr->valueIsHtml;
      }
      if (const auto* assign = cursiv::ast_cast<dot::ast::AssignStmt>(node))
        assignment |= assign->name == "label" &&
                      assign->value == "<I>title</I>" && assign->valueIsHtml;
    }
    if (!html || !ordinary || !concatenated || !assignment)
      return fail("native HTML/text attribute distinction was lost");
  }
  {
    const auto result = language.language.parser->parse(
        R"DOT(digraph "a" + /* " */ "b" { é [label="x\"" + "y"]; })DOT",
        cursiv::kNoCancel);
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty())
      return 1;
    const auto* graph = result.valueAs<dot::ast::Graph>();
    if (!graph || !graph->id || *graph->id != "ab") return 1;
    bool label = false, unicode = false;
    for (const auto* node : result.nodes()) {
      if (const auto* attr = cursiv::ast_cast<dot::ast::AttrPair>(node))
        label |= attr->name == "label" && attr->value && *attr->value == "x\"y";
      if (const auto* id = cursiv::ast_cast<dot::ast::NodeId>(node))
        unicode |= id->id == "é";
    }
    if (!label || !unicode) return 1;
  }

  static constexpr const char* kExamples[] = {
      CURSIV_EXAMPLE_DIR "/crazy.dot",
      CURSIV_EXAMPLE_DIR "/cluster.dot",
      CURSIV_EXAMPLE_DIR "/dg.dot",
      CURSIV_EXAMPLE_DIR "/JavaParser.variableInitializer.dot",
      CURSIV_TEST_DIR "/features.dot",
  };

  bool ok = true;
  for (const char* const path : kExamples) ok = parse_one(language, path) && ok;
  if (!ok) return fail("some example did not parse clean");

  std::puts("dot: every example parses");
  return 0;
}
