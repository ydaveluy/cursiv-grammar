// The smoke test of the language: parse every sample under example/ and
// check each one built a clean Graph.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "dot/CoreServices.hpp"
#include "dot/ast.hpp"

namespace {

void parse_one(const cursiv::CoreLanguage<dot::DotCoreServices,
                                          dot::DotSharedCoreServices>& language,
               const char* path) {
  const std::string text = cursiv::test::readFile(path);
  CHECK(!text.empty());

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text, path);

  const auto* const root = result.valueAs<dot::ast::Graph>();
  CHECK(root != nullptr);
}

void the_examples_parse() {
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
        cursiv::test::expectCleanParse(*language.language.parser, source);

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
    REQUIRE(html);
    REQUIRE(ordinary);
    REQUIRE(concatenated);
    CHECK(assignment);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        R"DOT(digraph "a" + /* " */ "b" { é [label="x\"" + "y"]; })DOT");

    const auto* graph = result.valueAs<dot::ast::Graph>();
    REQUIRE(graph);
    REQUIRE(graph->id);
    CHECK(*graph->id == "ab");
    bool label = false, unicode = false;
    for (const auto* node : result.nodes()) {
      if (const auto* attr = cursiv::ast_cast<dot::ast::AttrPair>(node))
        label |= attr->name == "label" && attr->value && *attr->value == "x\"y";
      if (const auto* id = cursiv::ast_cast<dot::ast::NodeId>(node))
        unicode |= id->id == "é";
    }
    REQUIRE(label);
    CHECK(unicode);
  }

  static constexpr const char* kExamples[] = {
      CURSIV_EXAMPLE_DIR "/crazy.dot",
      CURSIV_EXAMPLE_DIR "/cluster.dot",
      CURSIV_EXAMPLE_DIR "/dg.dot",
      CURSIV_EXAMPLE_DIR "/JavaParser.variableInitializer.dot",
      CURSIV_TEST_DIR "/features.dot",
  };

  for (const char* const path : kExamples) parse_one(language, path);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("dot_grammar_test");
}
