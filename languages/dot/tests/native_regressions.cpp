#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "dot/CoreServices.hpp"
#include "dot/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<dot::DotCoreServices, dot::DotSharedCoreServices,
                             dot::install_core_module>();
  struct Case {
    const char* name;
    const char* text;
    bool directed, strict;
    std::vector<std::string_view> nodes;
  };
  const std::vector<Case> cases = {
      {"unicode-identifiers",
       "graph G { 日本語; λ; 🙂; é; }",
       false,
       false,
       {"日本語", "λ", "🙂", "é"}},
      {"keyword-unicode",
       "digraph G { graphé; digraphλ; strict中; subgraph🙂; nodeé; edgeλ; }",
       true,
       false,
       {"graphé", "digraphλ", "strict中", "subgraph🙂", "nodeé", "edgeλ"}},
      {"numeric-split",
       "digraph G { 123abc -> z; }",
       true,
       false,
       {"123", "abc", "z"}},
      {"numeric-dot-split",
       "digraph G { 123.4.5 -> z; }",
       true,
       false,
       {"123.4", ".5", "z"}},
      {"empty-id", "digraph \"\" { \"\" -> z; }", true, false, {"", "z"}},
      {"bom-spaced", "\xEF\xBB\xBF graph G {a;}", false, false, {"a"}},
      {"bom-separated-nodes",
       "digraph G {a; \xEF\xBB\xBF b;}",
       true,
       false,
       {"a", "b"}},
      {"bom-name",
       "digraph G {\xEF\xBB\xBF"
       "b;}",
       true,
       false,
       {"\xEF\xBB\xBF"
        "b"}},
      {"simple",
       "digraph G { a -> b [label=\"x\"]; }",
       true,
       false,
       {"a", "b"}},
      {"node-groups",
       "digraph G { a,b,c [color=red]; a,b -> c,d; }",
       true,
       false,
       {"a", "b", "c", "d"}},
      {"groups-ports",
       "digraph G { a:p,b:q -> c:r,d:s [label=x]; }",
       true,
       false,
       {"a", "b", "c", "d"}},
      {"subgraph-attrs",
       "graph G { subgraph cluster { a; b; } [color=red]; }",
       false,
       false,
       {"a", "b"}},
      {"quoted-comments",
       "graph G { \"a\" /* \"wrong\" */ + \"b\"; }",
       false,
       false,
       {"ab"}},
      {"quoted-line-comments",
       "graph G { \"a\" // \"wrong\"\n+ \"b\"; }",
       false,
       false,
       {"ab"}},
      {"quoted-html-concat", "graph G { <a> + \"b\"; }", false, false, {"ab"}},
      {"quoted-escapes",
       "graph G { \"a\\\"b\\nc\\\\d\"; }",
       false,
       false,
       {"a\"b\\nc\\\\d"}},
      {"quoted-lf", "graph G { \"a\\\nb\"; }", false, false, {"ab"}},
      {"quoted-crlf", "graph G { \"a\\\r\nb\"; }", false, false, {"a\\\r\nb"}},
      {"html-nested",
       "graph G { <a <b<c>d>e>; }",
       false,
       false,
       {"a <b<c>d>e"}},
      {"case-keywords",
       "StRiCt DiGrApH G { NoDe [shape=box]; a -> b; }",
       true,
       true,
       {"a", "b"}},
      {"keywords-as-names",
       "graph G { graphx; node2; strict_x; graphé; \"edge\"; <node>; }",
       false,
       false,
       {"graphx", "node2", "strict_x", "graphé", "edge", "node"}},
      {"attributes",
       "graph G { a [label=one color=red][shape=box]; key=value; }",
       false,
       false,
       {"a"}},
      {"attr-macro",
       "graph G { node defaults=[shape=box]; a; }",
       false,
       false,
       {"a"}},
  };
  for (const auto& c : cases) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, c.text, c.name);
    const auto* graph = result.valueAs<dot::ast::Graph>();
    std::vector<std::string_view> names;
    bool parents = true;
    for (const auto* n : result.nodes()) {
      if (n != result.value && !n->parent) parents = false;
      if (const auto* id = cursiv::ast_cast<dot::ast::NodeId>(n)) {
        names.push_back(id->id);
        const auto* group = cursiv::ast_cast<dot::ast::NodeGroup>(id->parent);
        if (!group || std::find(group->nodes.begin(), group->nodes.end(), id) ==
                          group->nodes.end())
          parents = false;
      }
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    auto expected = c.nodes;
    std::sort(expected.begin(), expected.end());
    const auto validation =
        cursiv::test::validationHelper(language.language, c.text);

    REQUIRE(parents);
    REQUIRE(graph);
    CHECK(graph->directed == c.directed);
    CHECK(graph->strict_ == c.strict);
    CHECK(names == expected);
    CHECK(validation.diagnostics.empty());
  }
  for (const char* text : {"graph strict {}", "graph { a -- gRaPh }",
                           "graph { DIGRAPH -- x }", "graph { a [NoDe=x] }",
                           "graph { a:edge }", "graph { a [x=subgraph] }"}) {
    const auto parsed = language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  const auto groups = language.language.parser->parse(
      "digraph G { a:p,b:q -> c:r,d:s [label=x]; }", cursiv::kNoCancel);
  const auto* g = groups.valueAs<dot::ast::Graph>();
  const auto* stmt =
      g && g->statements.size() == 1
          ? cursiv::ast_cast<dot::ast::CompoundStmt>(g->statements[0])
          : nullptr;
  REQUIRE(stmt);
  REQUIRE(stmt->endpoints.size() == 2);
  REQUIRE(stmt->ops.size() == 1);
  CHECK(stmt->ops[0] == dot::ast::EdgeOp::directed);
  REQUIRE(stmt->attrs);
  REQUIRE(stmt->attrs->pairs.size() == 1);
  CHECK(stmt->attrs->pairs[0]->value == "x");
  for (std::size_t i = 0; i < 2; ++i) {
    const auto* group = std::get<dot::ast::NodeGroup*>(stmt->endpoints[i]);
    REQUIRE(group);
    CHECK(group->parent == stmt);
    REQUIRE(group->nodes.size() == 2);
    CHECK(group->nodes[0]->portName == (i == 0 ? "p" : "r"));
    CHECK(group->nodes[1]->portName == (i == 0 ? "q" : "s"));
  }
  for (const char* text : {"graph G { a -> b; }", "digraph G { a -- b; }",
                           "graph G { a [label]; }"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto result = cursiv::test::validationHelper(language.language, text);
    CHECK(result.diagnostics.size() == 1);
  }
  const std::string numericSource = "digraph G { 123abc -> z; }";
  const auto numeric =
      language.language.parser->parse(numericSource, cursiv::kNoCancel);
  const auto* ng = numeric.valueAs<dot::ast::Graph>();
  const auto* first =
      ng && ng->statements.size() == 2
          ? cursiv::ast_cast<dot::ast::CompoundStmt>(ng->statements[0])
          : nullptr;
  const auto* second =
      ng && ng->statements.size() == 2
          ? cursiv::ast_cast<dot::ast::CompoundStmt>(ng->statements[1])
          : nullptr;
  REQUIRE(first);
  REQUIRE(second);
  CHECK(first->ops.empty());
  REQUIRE(second->ops.size() == 1);
  CHECK(first->parent == ng);
  CHECK(second->parent == ng);
  const auto span = numeric.cst()[first->cstNodeId];
  CHECK(numericSource.substr(span.begin, span.end - span.begin) == "123");
  const auto bom = language.language.parser->parse("\xEF\xBB\xBFgraph G {a;}",
                                                   cursiv::kNoCancel);
  REQUIRE(!bom.accepted || bom.cst().recovered() || !bom.diagnostics.empty());
  for (const auto& c :
       {std::pair{"graph G { a -> b; }", "dot.edge-operator"},
        std::pair{"graph G { a [label]; }", "dot.attribute-value"}}) {
    const auto result =
        cursiv::test::validationHelper(language.language, c.first);
    REQUIRE(result.diagnostics.size() == 1);
    REQUIRE(result.diagnostics[0].code);
    REQUIRE(result.diagnostics[0].code->isString());
    CHECK(result.diagnostics[0].code->string() == c.second);
    REQUIRE(result.diagnostics[0].range.begin <
            result.diagnostics[0].range.end);
    CHECK(result.diagnostics[0].range.end <= std::string_view(c.first).size());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("dot_native_regressions");
}
