#include <algorithm>
// The smoke test of the language: every file in example/ parses clean and
// builds a KotlinFile.

#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "destructuring_cases.hpp"
#include "kotlin/CoreServices.hpp"
#include "kotlin/ast.hpp"
#include "modern_cases.hpp"

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> parts;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) parts.push_back(item);
  return parts;
}

void collection_candidates(const cursiv::Parser& parser) {
  struct Case {
    const char* name;
    const char* source;
    unsigned collections;
  };
  const Case cases[] = {
      {"one-empty-collection", "fun f(){\n[]\n}\n", 1},
      {"two-collection-statements", "fun f(){\n[]\n[1]\n}\n", 2},
      {"collection-fixture-section", R"KT(fun test() {
    []
    [1]
    [1, 2]
    [[]]
    [[1]]
    [1, []]
    [[], 1]
    [[], [1, []]]
    [1,
    2]
    [1,
    [2]]
}
)KT",
       18},
  };
  for (const auto& test : cases) {
    const auto result =
        cursiv::test::expectCleanParse(parser, test.source, test.name);
    unsigned collections = 0;
    for (const auto* node : result.nodes())
      collections +=
          cursiv::ast_cast<kotlin::ast::CollectionLiteral>(node) != nullptr;
    CHECK(collections == test.collections);
  }
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<kotlin::KotlinCoreServices,
                               kotlin::KotlinSharedCoreServices,
                               kotlin::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "class C { fun f() {} }\n");
  }

  const auto language = cursiv::createLanguage<kotlin::KotlinCoreServices,
                                               kotlin::KotlinSharedCoreServices,
                                               kotlin::install_core_module>();

  for (const auto* source :
       {"fun f() {}", "fun f(x: Int,) { f(x,) }", "class C(val x: Int,)",
        "class C { constructor(x: Int,) {} }", "typealias F = (Int,) -> Unit",
        "val f = fun(x: Int,) {}", "val x: List<Int,> = xs[0,]",
        "fun f() = xs.map { x: Int -> x as? Long }",
        "fun f() = xs.map { g: (Int) -> Unit -> g(1) }",
        "fun f() = xs.map { x: (Int)? -> x }",
        "fun f() { x..5; x.. .5; x?.foo() }"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const auto* source :
       {"fun f(,) {}", "fun f() { g(,) }", "class C(,)",
        "class C { constructor(,) {} }", "typealias F = (,) -> Unit",
        "val f = fun(,) {}", "val x: List<,> = xs", "val x: List<> = xs",
        "fun f() { xs[,] }", "context(,) fun f() {}",
        "fun f() = xs.map { x: Int; g() }", "fun f() = x : T", "fun f() = x.5",
        "fun f() = x ?.5", "fun f() = x ? .foo()",
        "fun f() = xs.map { g: (Int) -> Unit; g(1) }"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class A { fun b() {} }\nfun f(a: A) {\n    a::b\n    a::b\n}\n");
    const auto separate =
        std::ranges::any_of(parsed.nodes(), [](const auto* node) {
          const auto* block = cursiv::ast_cast<kotlin::ast::Block>(node);
          return block && block->statements.size() == 2 &&
                 cursiv::ast_cast<kotlin::ast::CallableReferenceExpr>(
                     block->statements[0]) &&
                 cursiv::ast_cast<kotlin::ast::CallableReferenceExpr>(
                     block->statements[1]);
        });

    CHECK(separate);
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "fun f() {\n    val a = b as List<Any>\n    g(a)\n    .5\n}\n");
    const auto separate =
        std::ranges::any_of(parsed.nodes(), [](const auto* node) {
          const auto* block = cursiv::ast_cast<kotlin::ast::Block>(node);
          if (!block || block->statements.size() != 3) return false;
          const auto* decimal =
              cursiv::ast_cast<kotlin::ast::Literal>(block->statements[2]);
          const auto* property =
              cursiv::ast_cast<kotlin::ast::PropertyDecl>(block->statements[0]);
          const auto* cast = property ? cursiv::ast_cast<kotlin::ast::CastExpr>(
                                            property->initializer)
                                      : nullptr;
          const auto* type =
              cast ? cursiv::ast_cast<kotlin::ast::UserType>(cast->type)
                   : nullptr;
          return type && type->segments.size() == 1 &&
                 type->segments[0]->name == "List" &&
                 type->segments[0]->typeArguments.size() == 1 &&
                 cursiv::ast_cast<kotlin::ast::CallExpr>(
                     block->statements[1]) &&
                 decimal && decimal->text == ".5";
        });

    CHECK(separate);
  }
  for (const auto& [text, count] :
       {std::pair{"val x = f(a < b, c >= d)", 2U},
        std::pair{"val x = f(a < b, c > d)", 2U},
        std::pair{"val x = f(a < b, c > (d))", 1U}}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto counted =
        std::ranges::any_of(parsed.nodes(), [&](const auto* node) {
          const auto* call = cursiv::ast_cast<kotlin::ast::CallExpr>(node);
          const auto* name =
              call ? cursiv::ast_cast<kotlin::ast::Ident>(call->callee)
                   : nullptr;
          return name && name->name == "f" && call->arguments.size() == count;
        });
    CHECK(counted);
  }
  // A line end ends a statement, unless the next line begins with an operator
  // that may stand there.
  for (const auto& [text, count, op] :
       {std::tuple{"fun f() {\n    a\n    b\n}\n", 2U, ""},
        std::tuple{"fun f() {\n    a - b\n}\n", 1U, "-"},
        std::tuple{"fun f() {\n    a\n    -b\n}\n", 2U, ""},
        std::tuple{"fun f() {\n    a\n    ?: b\n}\n", 1U, "?:"},
        std::tuple{"fun f() {\n    a\n    && b\n    c\n}\n", 2U, "&&"},
        std::tuple{"fun f() {\n    if (x) a else b\n    ?: c\n}\n", 1U, ""},
        std::tuple{"fun f() {\n    return a\n    ?: b\n}\n", 1U, ""}}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto stated =
        std::ranges::any_of(parsed.nodes(), [&](const auto* node) {
          const auto* block = cursiv::ast_cast<kotlin::ast::Block>(node);
          if (!block || block->statements.size() != count) return false;
          const auto* binary =
              cursiv::ast_cast<kotlin::ast::BinaryExpr>(block->statements[0]);
          return (binary ? binary->op : "") == op;
        });
    CHECK(stated);
  }
  collection_candidates(*language.language.parser);
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class A { fun run() {} }\nfun factory() = A()\n"
        "val reference = factory()::run\n");
    const auto bound =
        std::ranges::any_of(parsed.nodes(), [](const auto* node) {
          const auto* reference =
              cursiv::ast_cast<kotlin::ast::CallableReferenceExpr>(node);
          return reference && reference->name == "run" &&
                 cursiv::ast_cast<kotlin::ast::CallExpr>(reference->receiver);
        });

    CHECK(bound);
  }
  for (const auto source :
       {"val n = 1L; val m = 0x1uL; val b = 0b1U;",
        "fun f(x: Int) { when (x) { 1, 2, -> Unit; else -> Unit } }"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source : {"val n = 1l", "val n = 0x1ul", "val n = 0b1l"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const auto source :
       {"val n = 0; val x = 1__2L; val b = 0b0_1U; val h = 0x00_FF;",
        "val n = 01.2_3e-0_1; val x = .1_2F; val f = 01_2f;",
        "val n = 1._foo()"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source :
       {"val n = 00", "val n = 0_1U", "val n = 1_", "val n = 1_L",
        "val n = 1_.0", "val n = 1.0_e1", "val n = 1e_1", "val n = 1e1_",
        "val n = 1_f", "val n = 0x_FF", "val n = 0xFF_", "val n = 0b_1",
        "val n = 0b1_U"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  kotlin_destructuring::run(language.language);

  kotlin_audit::modern_cases(*language.language.parser);

  for (const auto source :
       {R"KT(val x="// literal /* text */")KT",
        R"KT(val x=" a ${ 1 + 2 } b ")KT", "val `if`=1",
        "val context=1\nfun get()=context",
        "fun f(){try{}catch(e:Exception,){}}",
        "var x:Int=1\nset(value,){field=value}",
        "val x:Number\nfield:Int=1\nget()=field",
        "val x:Int\nprivate field:Int", "@A(xs=[1,2,]) class C",
        "fun f(){a[1,2,]}", "val x={a:Int,b:Int,->a+b}",
        "fun f(){a@ b@ val x=1}"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source :
       {"val if=1", "fun f(){if@ while(true){break@if}}", "val x=١",
        "val x=\"a\nb\"", "val `a\nb`=1", "val c='\n'", "fun f(){try{}}",
        "val x:A|B=TODO()"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "val x:Number\nprivate field:Int=1\nget()=field\nfun f(){a@ b@ val "
        "y=1}");
    bool components = false, labels = false;
    for (const auto* n : r.nodes()) {
      if (const auto* p = cursiv::ast_cast<kotlin::ast::PropertyDecl>(n))
        components |= p->backingField && p->getter && p->backingField->type &&
                      p->backingField->initializer &&
                      p->backingField->modifiers.size() == 1;
      if (const auto* d = cursiv::ast_cast<kotlin::ast::LabeledDeclaration>(n))
        labels |= d->labels.size() == 2 && d->labels[0] == "a@" &&
                  d->labels[1] == "b@" &&
                  cursiv::ast_cast<kotlin::ast::PropertyDecl>(d->declaration);
    }

    CHECK(components);
    CHECK(labels);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, R"KT(val x=" a ${ 1 + 2 } b ")KT");
    bool literalText = false;
    for (const auto* n : r.nodes()) {
      if (const auto* text = cursiv::ast_cast<kotlin::ast::StringLiteral>(n))
        literalText |= text->parts.size() == 3 &&
                       text->parts[0]->text == " a " && text->parts[1]->expr &&
                       text->parts[2]->text == " b ";
    }

    CHECK(literalText);
  }
  for (const auto source :
       {"public typealias T = Int\n", "package foo\nclass C\n"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source : {"public typealiasT = Int\n", "private packagefoo\n",
                            "class C { typealiasT = Int }\n"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  std::vector<std::string> paths = split(CURSIV_SAMPLES, ',');
  const std::vector<std::string> testPaths = split(CURSIV_TEST_SAMPLES, ',');
  paths.insert(paths.end(), testPaths.begin(), testPaths.end());

  for (const std::string& path : paths) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<kotlin::ast::KotlinFile>();
    CHECK(root != nullptr);
  }

  for (const char* modifiers : {"@A suspend @B", "@A @B"}) {
    const std::string source =
        "val f: " + std::string(modifiers) + " () -> Unit = TODO()\n";
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const kotlin::ast::FunctionType* type = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<kotlin::ast::FunctionType>(node))
        type = value;
    const bool wantSuspend =
        std::string_view(modifiers).find("suspend") != std::string_view::npos;

    REQUIRE(type);
    REQUIRE(type->annotations.size() == 2);
    CHECK(type->isSuspend == wantSuspend);
    CHECK(type->returnType);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("kotlin_grammar_test");
}
