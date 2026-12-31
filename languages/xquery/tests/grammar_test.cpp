#include "audit_regressions.hpp"
#include "native_followup.hpp"
#include "native_types.hpp"
// The smoke test of the language: every corpus document parses clean, the
// feature document (constructs no corpus file exercises) parses clean too,
// and module.xq is read back field by field to catch a converter that
// silently mismaps its value.

#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "xquery/CoreServices.hpp"
#include "xquery/ast.hpp"

namespace {

// AST classes are not polymorphic: identify a node by its tag, then cast.
template <class T>
const T* as(const cursiv::AstNode* node) {
  return (node != nullptr && node->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(node)
             : nullptr;
}

const char* const kExamples[] = {
    "antlr-query-examples/and.xq",
    "antlr-query-examples/arecord.xq",
    "antlr-query-examples/arrow-expression-extractor.xq",
    "antlr-query-examples/awindow.xq",
    "antlr-query-examples/a.xq",
    "antlr-query-examples/axq-extract-variables.xq",
    "antlr-query-examples/boolean-ebv.xq",
    "antlr-query-examples/compound-ebv.xq",
    "antlr-query-examples/conditional-expression-swaps.xq",
    "antlr-query-examples/decls.xq",
    "antlr-query-examples/enchanced-fors-to-forint.xq",
    "antlr-query-examples/enums-java.xq",
    "antlr-query-examples/evf.xq",
    "antlr-query-examples/examplemodule.xq",
    "antlr-query-examples/extraction.xq",
    "antlr-query-examples/find-unused-classes.xq",
    "antlr-query-examples/find-unused-variables.xq",
    "antlr-query-examples/grained-analysis.xq",
    "antlr-query-examples/if-merging.xq",
    "antlr-query-examples/if-splitting.xq",
    "antlr-query-examples/java-null-check-error-detector.xq",
    "antlr-query-examples/javascript-client-communication.xq",
    "antlr-query-examples/java-semantics.xq",
    "antlr-query-examples/java-to-axq-generator.xq",
    "antlr-query-examples/k.xq",
    "antlr-query-examples/lsp-positions.xq",
    "antlr-query-examples/lsp.xq",
    "antlr-query-examples/mod.xq",
    "antlr-query-examples/node-ebv.xq",
    "antlr-query-examples/number-ebv.xq",
    "antlr-query-examples/parameters-vs-vars.xq",
    "antlr-query-examples/paren.xq",
    "antlr-query-examples/plotter.xq",
    "antlr-query-examples/puml-java-inheritance.xq",
    "antlr-query-examples/record-fields.xq",
    "antlr-query-examples/recursion.xq",
    "antlr-query-examples/regex2.xq",
    "antlr-query-examples/regex.xq",
    "antlr-query-examples/simplemodulemanagement.xq",
    "antlr-query-examples/streams-to-iterative.xq",
    "antlr-query-examples/string-ebv.xq",
    "antlr-query-examples/string-literals-in-parser-rules.xq",
    "antlr-query-examples/test.xq",
    "antlr-query-examples/various-declarations.xq",
    "antlr-query-examples/window.xq",
    "antlr-query-examples/xeka.xq",
    "antlr-query-examples/xquery-record-fields.xq",
    "basic/basic_01.xq",
    "basic/basic_02.xq",
    "basic/basic_03.xq",
    "basic/basic_04.xq",
    "basic/basic_05.xq",
    "basic/basic_06.xq",
    "basic/basic_07.xq",
    "basic/basic_08.xq",
    "basic/basic_09.xq",
    "basic/basic_10.xq",
    "basic/basic_11.xq",
    "basic/basic_12.xq",
    "basic/basic_13.xq",
    "basic/basic_14.xq",
    "basic/basic_15.xq",
    "basic/basic_16.xq",
    "basic/basic_17.xq",
    "constructors/constructors_01.xq",
    "constructors/constructors_02.xq",
    "constructors/constructors_03.xq",
    "constructors/constructors_04.xq",
    "constructors/constructors_05.xq",
    "constructors/constructors_06.xq",
    "constructors/constructors_07.xq",
    "constructors/constructors_08.xq",
    "constructors/constructors_09.xq",
    "constructors/constructors_10.xq",
    "constructors/constructors_11.xq",
    "constructors/constructors_12.xq",
    "constructors/constructors_13.xq",
    "control/control_01.xq",
    "control/control_02.xq",
    "control/control_03.xq",
    "control/control_04.xq",
    "control/control_05.xq",
    "control/control_06.xq",
    "control/control_07.xq",
    "control/control_08.xq",
    "crud/crud_1.xq",
    "crud/crud_txt.xq",
    "flwor/flwor_01.xq",
    "flwor/flwor_02.xq",
    "flwor/flwor_03.xq",
    "flwor/flwor_04.xq",
    "flwor/flwor_05.xq",
    "flwor/flwor_06.xq",
    "flwor/flwor_07.xq",
    "flwor/flwor_08.xq",
    "flwor/flwor_09.xq",
    "flwor/flwor_10.xq",
    "flwor/flwor_11.xq",
    "flwor/flwor_12.xq",
    "flwor/flwor_13.xq",
    "flwor/flwor_14.xq",
    "flwor/flwor_15.xq",
    "flwor/flwor_16.xq",
    "flwor/flwor_17.xq",
    "flwor/flwor_18.xq",
    "flwor/flwor_19.xq",
    "module.xq",
    "types/types_01.xq",
    "types/types_02.xq",
    "types/types_03.xq",
    "types/types_04.xq",
    "types/types_05.xq",
    "types/types_06.xq",
    "types/types_07.xq",
    "types/types_08.xq",
    "types/types_09.xq",
    "types/types_10.xq",
    "types/types_11.xq",
    "types/types_12.xq",
    "types/types_13.xq",
    "types/types_14.xq",
    "types/types_15.xq",
    "types/types_16.xq",
    "types/types_17.xq",
    "types/types_18.xq",
    "types/types_19.xq",
    "types/types_20.xq",
    "types/types_21.xq",
    "xpath4features/xpath4features_01.xq",
    "xpath4features/xpath4features_02.xq",
    "xpath4features/xpath4features_03.xq",
    "xpath4features/xpath4features_04.xq",
    "xpath4features/xpath4features_05.xq",
    "xpath4features/xpath4features_06.xq",
    "xpath4features/xpath4features_07.xq",
    "xpath4features/xpath4features_08.xq",
    "xpath4features/xpath4features_09.xq",
    "xpath4features/xpath4features_10.xq",
    "xpath4features/xpath4features_11.xq",
    "xpath4features/xpath4features_12.xq",
    "xpath4features/xpath4features_13.xq",
    "xpath4features/xpath4features_14.xq",
    "xpath4features/xpath4features_15.xq",
    "xpath4features/xpath4features_16.xq",
    "xpath4features/xpath4features_17.xq",
    "xpath4features/xpath4features_18.xq",
    "xpath4features/xpath4features_19.xq",
};

// The first item of a query's body: MainModule::body is always a
// SequenceExpr, even for one expression.
const xquery::ast::Expr* first_body_item(const cursiv::ParseResult& result) {
  const auto* const ql = as<xquery::ast::QueryList>(result.value);
  if (ql == nullptr || ql->modules.empty()) return nullptr;
  const xquery::ast::Module* const mod = ql->modules[0];
  if (mod == nullptr || mod->main == nullptr) return nullptr;
  const auto* const body = as<xquery::ast::SequenceExpr>(mod->main->body);
  if (body == nullptr || body->items.empty()) return nullptr;
  return body->items[0];
}

// A step position reaches both an unprefixed call (`name(args)`) and an
// abbreviated kind-test step (`element(...)`, AxisStep via
// SimpleNodeTest); an ExprSingle position reaches both an unprefixed
// call and a keyword-led construct like `if(...)`. Reserved function names
// must keep the specific reading in both cases, never CallExpr
// -- but only the bare spelling: a name merely starting with one
// (`elementCount`) or qualified by a reserved word as its prefix (the
// ubiquitous `fn:` namespace) is an ordinary call.
void check_reserved_function_names(const auto& language) {
  struct Probe {
    const char* text;
    bool wantCall;
    const char* what;
  };
  static const Probe probes[] = {
      {"if(true()) then 1 else 2", false, "if(...) then ... else ..."},
      {"element(a)", false, "element(...)"},
      {"text()", false, "text()"},
      {"node()", false, "node()"},
      {"map{\"a\":1}", false, "map{...}"},
      {"fn:true()", true, "a call qualified by the fn: prefix"},
      {"element:local()", true, "a kind test name as a namespace prefix"},
      {"count()", true, "a non-reserved keyword used as a function"},
      {"Q{urn:t}element()", true,
       "an expanded name with a reserved local part"},
      {"element-test()", true, "a hyphen inside an NCName"},
      {"elementCount()", true, "a call merely starting with a reserved word"},
  };

  for (const Probe& p : probes) {
    const cursiv::ParseResult result =
        language.language.parser->parse(p.text, cursiv::kNoCancel);
    const xquery::ast::Expr* const first = first_body_item(result);
    const bool isCall = as<xquery::ast::CallExpr>(first) != nullptr;
    CHECK(first != nullptr);
    if (first != nullptr) CHECK(isCall == p.wantCall);
  }

  for (const auto* text : {"fn()", "/fn()", "1 ! fn()", "array()"}) {
    const auto r = language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<xquery::XQueryCoreServices,
                                               xquery::XQuerySharedCoreServices,
                                               xquery::install_core_module>();

  xquery_native_types::run(language);
  xquery_native_followup::run(language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<xquery::ast::QueryList>();
    CHECK(root != nullptr);
  }

  // features.xq: constructs the corpus never exercises (record/type decls,
  // window clauses, let destructuring, typeswitch unions, lookups, update
  // facility, string templates, validate, pragmas, direct constructors with
  // embedded expressions and every content kind).
  {
    const std::string text = cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<xquery::ast::QueryList>();
    CHECK(root != nullptr);
  }

  // module.xq, read back field by field.
  const std::string moduleText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/module.xq");
  const cursiv::ParseResult result =
      language.language.parser->parse(moduleText, cursiv::kNoCancel);
  const auto& queryList =
      *static_cast<const xquery::ast::QueryList*>(result.value);
  REQUIRE(queryList.modules.size() == 1);

  const xquery::ast::Module& mod = *queryList.modules[0];
  CHECK(mod.version == "4.0");
  REQUIRE(mod.main != nullptr);
  const xquery::ast::MainModule& main = *mod.main;
  REQUIRE(main.prolog != nullptr);
  REQUIRE(main.prolog->items.size() == 3);

  const auto* const ns =
      std::get_if<xquery::ast::NamespaceDecl*>(&main.prolog->items[0]);
  REQUIRE(ns != nullptr);
  REQUIRE(*ns != nullptr);
  CHECK((*ns)->prefix == "ex");
  CHECK((*ns)->uri == "http://example.com");

  const auto* const varDecl =
      std::get_if<xquery::ast::VarDecl*>(&main.prolog->items[1]);
  REQUIRE(varDecl != nullptr);
  REQUIRE(*varDecl != nullptr);
  CHECK((*varDecl)->name == "base");
  const auto* const varValue =
      as<xquery::ast::StringLiteral>((*varDecl)->value);
  REQUIRE(varValue != nullptr);
  CHECK(varValue->value == "http://example.com/");

  const auto* const fn =
      std::get_if<xquery::ast::FunctionDecl*>(&main.prolog->items[2]);
  REQUIRE(fn != nullptr);
  REQUIRE(*fn != nullptr);
  CHECK((*fn)->name == "ex:greet");
  REQUIRE((*fn)->params.size() == 1);
  CHECK((*fn)->params[0]->name == "name");

  REQUIRE(main.body != nullptr);
  const auto* const body = as<xquery::ast::SequenceExpr>(main.body);
  REQUIRE(body != nullptr);
  REQUIRE(body->items.size() == 1);
  const auto* const call = as<xquery::ast::CallExpr>(body->items[0]);
  REQUIRE(call != nullptr);
  CHECK(call->name == "ex:greet");
  REQUIRE(call->args != nullptr);
  REQUIRE(call->args->positional.size() == 1);
  const auto* const arg =
      as<xquery::ast::StringLiteral>(call->args->positional[0]);
  REQUIRE(arg != nullptr);
  CHECK(arg->value == "World");

  check_reserved_function_names(language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("xquery_grammar_test");
}
