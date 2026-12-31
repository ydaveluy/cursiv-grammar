// The smoke test of the language: parse every file under example/, the way a
// workspace would.

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "csharp/CoreServices.hpp"
#include "csharp/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "modern_cases.hpp"
#include "raw_layout_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<csharp::CSharpCoreServices,
                                               csharp::CSharpSharedCoreServices,
                                               csharp::install_core_module>();
  csharp_raw_layout::run(language.language);

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "class C { int value = 8 >> 1 >> 1 < 5; }");
    const csharp::ast::BinaryExpr* comparison = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* binary = cursiv::ast_cast<csharp::ast::BinaryExpr>(node);
          binary && binary->op == "<")
        comparison = binary;
    }
    const auto* shift =
        comparison ? cursiv::ast_cast<csharp::ast::BinaryExpr>(comparison->left)
                   : nullptr;
    const auto* left =
        shift ? cursiv::ast_cast<csharp::ast::BinaryExpr>(shift->left)
              : nullptr;

    REQUIRE(shift);
    CHECK(shift->op == ">>");
    REQUIRE(left);
    CHECK(left->op == ">>");
  }
  for (const char* op : {">>", ">>>", "<<"}) {
    const std::string source =
        std::string("class C { int value = 8 ") + op + " 1; }";
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const char* op : {"> >", ">/* gap */>", ">> >", "< <"}) {
    const std::string source =
        std::string("class C { int value = 8 ") + op + " 1; }";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const char* op : {"> >=", ">/* gap */>=", ">> >="}) {
    const std::string source =
        std::string("class C { void M() { int x = 8; x ") + op + " 1; } }";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  csharp_audit::modern_cases(*language.language.parser);

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "ref struct S { A<X>.B<Y> x; int?[] y; int[]? z; string a = $\"{1}\"; "
        "string b = $@\"{2}\"; }");

    bool generic = false, nullableArray = false, arrayNullable = false;
    bool regular = false, verbatim = false, refStruct = false;
    for (const auto* node : result.nodes()) {
      if (const auto* type = cursiv::ast_cast<csharp::ast::Type>(node)) {
        if (type->segments.size() == 2 && type->segments[0]->name == "A" &&
            type->segments[1]->name == "B")
          generic = type->segments[0]->arguments.size() == 1 &&
                    type->segments[1]->arguments.size() == 1;
        if (type->suffixes.size() == 2) {
          nullableArray |=
              type->suffixes[0] == "?" && type->suffixes[1] == "[]";
          arrayNullable |=
              type->suffixes[0] == "[]" && type->suffixes[1] == "?";
        }
      }
      if (const auto* str =
              cursiv::ast_cast<csharp::ast::InterpolatedStringExpr>(node)) {
        regular |= !str->verbatim;
        verbatim |= str->verbatim;
      }
      if (const auto* decl = cursiv::ast_cast<csharp::ast::StructDecl>(node))
        for (auto modifier : decl->modifiers) refStruct |= modifier == "ref";
    }
    REQUIRE(generic);
    REQUIRE(nullableArray);
    REQUIRE(arrayNullable);
    REQUIRE(regular);
    REQUIRE(verbatim);
    CHECK(refStruct);
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class List<T> {} class C { int value; int[] items; "
        "ref int P => ref value; ref int this[int i] => ref items[i]; "
        "string closed = nameof(List<int>); string simple = nameof(C.value); "
        "}");

    bool property = false, indexer = false, closed = false, simple = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<csharp::ast::PropertyDecl>(node))
        property |=
            value->isRefBody && value->refKind == "ref" && value->exprBody;
      if (const auto* value = cursiv::ast_cast<csharp::ast::IndexerDecl>(node))
        indexer |=
            value->isRefBody && value->refKind == "ref" && value->exprBody;
      if (const auto* value = cursiv::ast_cast<csharp::ast::NameofExpr>(node)) {
        const auto* target =
            cursiv::ast_cast<csharp::ast::NameExpr>(value->target);
        closed |= target && target->name == "List" &&
                  target->typeArguments.size() == 1;
        simple |= value->text == "C.value";
      }
    }
    REQUIRE(property);
    REQUIRE(indexer);
    REQUIRE(closed);
    CHECK(simple);
  }
  for (
      const auto source :
      {R"CS(class C { int a = 1__2; int b = 0x__F; int c = 0b__11; double d = 1.2__3e4__5; })CS",
       R"CS(class C { System.ReadOnlySpan<byte> A() => @"text"u8; System.ReadOnlySpan<byte> B() => @"text"U8; })CS",
       R"CS(class C { System.ReadOnlySpan<byte> A() => "text"U8; System.ReadOnlySpan<byte> B() => """text"""U8; char esc = '\e'; })CS",
       R"CS(class C { void M() { System.Span<int> a = stackalloc int[] {1,2}; System.Span<int> b = stackalloc[] {1,2}; } })CS"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const auto literal :
       {"1_", "0x_", "0xF_", "0b_", "0b1_", "1_e2", "1e2_", "1.2_", "1.2_e3"}) {
    const std::string source =
        std::string("class C { double value = ") + literal + "; }";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        R"CS(class C { char a = 'é', b = '\uD800', c = '\U00000061'; string s = "😀\U0001F600"; })CS");
  }
  for (const auto source : {"class C { char c = '😀'; }",
                            R"CS(class C { char c = '\U0001F600'; })CS"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = language.language.parser->parse(
        R"CS(class C { string value = """"""; })CS", cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "ref struct S { public ref int value; } "
        "class C { void M((int,int)[] pairs) { var (a, (b,c)) = (1,(2,3)); "
        "foreach ((int x, int y) in pairs) { } scoped System.Span<int> local = "
        "default; "
        "[System.Obsolete] static void Local() {} "
        "System.Action action = static delegate { }; } } "
        "class Generic<T> where T : allows ref struct {}");

    bool deconstruct = false, typed_foreach = false, scoped = false;
    bool local_attribute = false, static_method = false, ref_field = false,
         constraint = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::DeconstructionExpr>(node))
        deconstruct |= value->designation &&
                       value->designation->items.size() == 2 &&
                       value->designation->items[1]->items.size() == 2;
      if (const auto* value = cursiv::ast_cast<csharp::ast::ForeachStmt>(node))
        typed_foreach |= cursiv::ast_cast<csharp::ast::TupleExpr>(
                             value->deconstructExpression) != nullptr;
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::LocalVarDeclStmt>(node))
        scoped |= value->scoped;
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::LocalFunctionDeclStmt>(node))
        local_attribute |=
            value->name == "Local" && value->attributes.size() == 1;
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::AnonymousMethodExpr>(node))
        static_method |= value->isStatic();
      if (const auto* value = cursiv::ast_cast<csharp::ast::FieldDecl>(node))
        ref_field |= value->refKind == "ref";
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::TypeParamConstraintClause>(node))
        for (const auto keyword : value->keywordConstraints)
          constraint |= keyword == "allowsrefstruct";
    }
    REQUIRE(deconstruct);
    REQUIRE(typed_foreach);
    REQUIRE(scoped);
    REQUIRE(local_attribute);
    REQUIRE(static_method);
    REQUIRE(ref_field);
    CHECK(constraint);
  }

  // What a statement reads as: a declaration whenever it can be one, and `new`
  // with arguments or an initializer as an object.
  {
    struct Case {
      std::string_view statement;
      std::size_t locals, assignments, declarations, objects, arrays;
    };
    static constexpr Case cases[] = {{"T a;", 1, 0, 0, 0, 0},
                                     {"T a = 1, b;", 1, 0, 0, 0, 0},
                                     {"a * b = c;", 1, 0, 0, 0, 0},
                                     {"dynamic a = dynamic.b;", 1, 0, 0, 0, 0},
                                     {"a = ref b;", 0, 1, 0, 0, 0},
                                     {"a >>= b = c;", 0, 2, 0, 0, 0},
                                     {"var (a, b) = c;", 0, 1, 0, 0, 0},
                                     {"f(out T a);", 0, 0, 1, 0, 0},
                                     {"a = b * c;", 0, 1, 0, 0, 0},
                                     {"f(a * b);", 0, 0, 0, 0, 0},
                                     {"using (T a = b) ;", 1, 0, 0, 0, 0},
                                     {"using (a = b) ;", 0, 1, 0, 0, 0},
                                     {"var a = new T(1);", 1, 0, 0, 1, 0},
                                     {"a = new T { 1 };", 0, 1, 0, 1, 0},
                                     {"a = new T[] { 1 };", 0, 1, 0, 1, 0},
                                     {"a = new T[1] { 2 };", 0, 1, 0, 0, 1},
                                     {"a = new(x, y);", 0, 1, 0, 1, 0},
                                     {"a = new T;", 0, 1, 0, 0, 1}};
    for (const auto& c : cases) {
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser,
          "class C { void M() { " + std::string(c.statement) + " } }",
          c.statement);
      using namespace csharp::ast;
      CHECK(csharp_audit::nodes<LocalVarDeclStmt>(result).size() == c.locals);
      CHECK(csharp_audit::nodes<AssignExpr>(result).size() == c.assignments);
      CHECK(csharp_audit::nodes<DeclarationExpr>(result).size() ==
            c.declarations);
      CHECK(csharp_audit::nodes<ObjectCreationExpr>(result).size() ==
            c.objects);
      CHECK(csharp_audit::nodes<ArrayCreationExpr>(result).size() == c.arrays);
    }
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "class C { void M() { var (a, b) = c; } }");
    const auto assignments =
        csharp_audit::nodes<csharp::ast::AssignExpr>(result);
    REQUIRE(assignments.size() == 1);
    CHECK(cursiv::ast_cast<csharp::ast::DeconstructionExpr>(
        assignments[0]->target));
  }

  // The token after the `>` tells type arguments from two comparisons.
  for (const auto& [call, count] :
       {std::pair{"f(a < b, c > d);", 2U}, std::pair{"f(a < b, c >= d);", 2U},
        std::pair{"f(a < b, c >> d);", 2U}, std::pair{"f(a < b, c > -d);", 2U},
        std::pair{"f(a < b, c > +d);", 2U}, std::pair{"f(a < b, c > *d);", 2U},
        std::pair{"f(a < b, c > (d));", 1U}, std::pair{"f(a < b, c > .d);", 1U},
        std::pair{"f(x.a < b, c > -d);", 2U}}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class C { void M() { " + std::string(call) + " } }", call);
    CHECK(csharp_audit::nodes<csharp::ast::InvokeExpr>(result)
              .front()
              ->args.size() == count);
  }

  {
    const auto valid = cursiv::test::validationHelper(
        language.language,
        R"CS(class C { int @namespace; string value = """"a """ b""""; })CS");
    const auto invalid = cursiv::test::validationHelper(
        language.language, R"CS(class C { string value = """a""""; })CS");
    CHECK(valid.diagnostics.empty());
    REQUIRE(invalid.diagnostics.size() == 1);
    const auto reserved = language.language.parser->parse(
        "class C { int namespace; }", cursiv::kNoCancel);
    CHECK(!reserved.accepted || reserved.cst().recovered() ||
          !reserved.diagnostics.empty());
  }

  for (const auto source :
       {"interface I; enum E;",
        "ref struct S { public ref int value; } class C { void M(ref int v) { "
        "S s = new S {value = ref v}; } }",
        "[assembly: global::System.Obsolete] class C { void M() { Target(arg: "
        "global::System.String.Empty); } }"}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);

    if (std::string_view(source).find("value = ref") !=
        std::string_view::npos) {
      bool retained = false;
      for (const auto* node : result.nodes()) {
        if (const auto* member =
                cursiv::ast_cast<csharp::ast::ObjectInitMember>(node))
          retained |= member->name == "value" && member->isRef && member->value;
      }
      REQUIRE(retained);
    }
  }

  int count = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".cs") continue;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<csharp::ast::CompilationUnit>();
    REQUIRE(root != nullptr);
    ++count;
  }
  REQUIRE(count != 0);

  for (const char* constraints :
       {"class, System.IDisposable, new()",
        "class, System.IDisposable, new ( )",
        "class, System.IDisposable, new/*before*/(/*inside*/)",
        "class, System.IDisposable"}) {
    const std::string source =
        "class C<T> where T : " + std::string(constraints) + " {}";
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const csharp::ast::TypeParamConstraintClause* clause = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::TypeParamConstraintClause>(node))
        clause = value;
    }
    const bool wantNew =
        std::string_view(constraints).find("new") != std::string_view::npos;

    REQUIRE(clause);
    CHECK(clause->name == "T");
    CHECK(clause->hasNew() == wantNew);
    REQUIRE(clause->typeConstraints.size() == 1);
    REQUIRE(clause->keywordConstraints.size() == (wantNew ? 2u : 1u));
    CHECK(clause->keywordConstraints[0] == "class");
    CHECK(!wantNew || clause->keywordConstraints[1] == "new()");
  }

  for (const std::string_view modifiers :
       {"", "async", "static", "async static", "static async"}) {
    for (const char* body : {"() => 1", "delegate { }"}) {
      const std::string source =
          "class C { System.Delegate f = " + std::string(modifiers) + " " +
          body + "; }";
      const auto parsed = cursiv::test::expectCleanParse(
          *language.language.parser, source, source);
      const bool wantAsync = modifiers.find("async") != std::string_view::npos;
      const bool wantStatic =
          modifiers.find("static") != std::string_view::npos;
      unsigned matches = 0;
      for (const auto* node : parsed.nodes()) {
        if (const auto* value = cursiv::ast_cast<csharp::ast::LambdaExpr>(node))
          matches +=
              value->isAsync() == wantAsync && value->isStatic() == wantStatic;
        if (const auto* value =
                cursiv::ast_cast<csharp::ast::AnonymousMethodExpr>(node))
          matches +=
              value->isAsync() == wantAsync && value->isStatic() == wantStatic;
      }

      CHECK(matches == 1);
    }
  }

  // Braces of assignments initialize an object, others a collection.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class C { object a = new A { X = { y = 3 }, Y = { 1, 2 }, Z = { } }; "
        "}");
    std::vector<const csharp::ast::ObjectInitMember*> members;
    for (const auto* node : parsed.nodes())
      if (const auto* member =
              cursiv::ast_cast<csharp::ast::ObjectInitMember>(node))
        members.push_back(member);
    const auto initializes = [&](std::string_view name) {
      const auto member = std::ranges::find(
          members, name, &csharp::ast::ObjectInitMember::name);
      return member != members.end() &&
             cursiv::ast_cast<csharp::ast::ObjectInitializerExpr>(
                 (*member)->value) != nullptr;
    };
    CHECK(initializes("X"));
    CHECK(!initializes("Y"));
    CHECK(initializes("Z"));
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class C { System.Delegate f = async static async () => 1; "
        "System.Delegate g = static async static delegate { }; }");
    const csharp::ast::LambdaExpr* lambda = nullptr;
    const csharp::ast::AnonymousMethodExpr* method = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* value = cursiv::ast_cast<csharp::ast::LambdaExpr>(node))
        lambda = value;
      if (const auto* value =
              cursiv::ast_cast<csharp::ast::AnonymousMethodExpr>(node))
        method = value;
    }

    REQUIRE(lambda);
    REQUIRE(method);
    REQUIRE(lambda->isAsync());
    REQUIRE(lambda->isStatic());
    REQUIRE(method->isAsync());
    REQUIRE(method->isStatic());
    REQUIRE(lambda->modifiers.size() == 3);
    CHECK(lambda->modifiers[0] == "async");
    CHECK(lambda->modifiers[1] == "static");
    CHECK(lambda->modifiers[2] == "async");
    REQUIRE(method->modifiers.size() == 3);
    CHECK(method->modifiers[0] == "static");
    CHECK(method->modifiers[1] == "async");
    CHECK(method->modifiers[2] == "static");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("csharp_grammar_test");
}
