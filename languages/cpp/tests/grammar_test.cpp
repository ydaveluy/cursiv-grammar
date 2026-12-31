#include "attribute_cases.hpp"
// The smoke test of the language: every file in example/ parses without
// recovery and builds a TranslationUnit.

#include <filesystem>
#include <string>
#include <vector>

#include "cpp/CoreServices.hpp"
#include "cpp/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<cpp::CppCoreServices, cpp::CppSharedCoreServices,
                             cpp::install_core_module>();
  cpp_attribute_cases::run(*language.language.parser);
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "auto x = [v(42), w{43}, u = 44]{ return v + w + u; };");
    const cpp::ast::LambdaExpr* lambda = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* expr = cursiv::ast_cast<cpp::ast::LambdaExpr>(node))
        lambda = expr;

    REQUIRE(lambda);
    REQUIRE(lambda->captures.size() == 3);
    const auto* capture = lambda->captures[0];
    const auto* value = cursiv::ast_cast<cpp::ast::IntLit>(capture->init);
    CHECK(capture->name == "v");
    REQUIRE(value);
    CHECK(value->text == "42");
    REQUIRE(lambda->captures[1]->init);
    CHECK(lambda->captures[2]->init);
  }
  {
    auto checked = cursiv::test::validationHelper(
        language.language, "[[v::tokens(const, class, return, if)]] int n;");
    CHECK(checked.diagnostics.empty());
    checked.dispose();
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "int value = 8 >> 1 >> 1 < 5;");
    const cpp::ast::BinaryExpr* comparison = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* binary = cursiv::ast_cast<cpp::ast::BinaryExpr>(node);
          binary && binary->op == "<")
        comparison = binary;
    }
    const auto* shift =
        comparison ? cursiv::ast_cast<cpp::ast::BinaryExpr>(comparison->left)
                   : nullptr;
    const auto* left =
        shift ? cursiv::ast_cast<cpp::ast::BinaryExpr>(shift->left) : nullptr;

    REQUIRE(shift);
    CHECK(shift->op == ">>");
    REQUIRE(left);
    CHECK(left->op == ">>");
  }
  for (const char* op : {">>", "<<"}) {
    const std::string source = std::string("int value = 8 ") + op + " 1;";
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const char* op : {"> >", ">/* gap */>", "< <"}) {
    const std::string source = std::string("int value = 8 ") + op + " 1;";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "int f(){ MyClass *test= new MyClass; test->foo(); }");
    const auto* unit =
        cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
    const auto* function =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<cpp::ast::FunctionDef>(unit->items[0])
            : nullptr;
    const auto* declaration =
        function && function->body && function->body->items.size() == 2
            ? cursiv::ast_cast<cpp::ast::Declaration>(function->body->items[0])
            : nullptr;
    const auto* declarator = declaration && declaration->declarators.size() == 1
                                 ? declaration->declarators[0]->declarator
                                 : nullptr;
    const auto* name = declarator
                           ? cursiv::ast_cast<cpp::ast::Ident>(declarator->name)
                           : nullptr;

    REQUIRE(name);
    CHECK(name->name == "test");
    REQUIRE(declarator->pointers.size() == 1);
    CHECK(declarator->pointers[0]->kind == "*");
    CHECK(!declarator->pointers[0]->memberOf);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "double totalArea(const Shape& a, const Shape& b) { return 0; }");
    const auto* unit =
        cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
    const auto* function =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<cpp::ast::FunctionDef>(unit->items[0])
            : nullptr;
    const auto* suffix = function && function->declarator &&
                                 function->declarator->suffixes.size() == 1
                             ? cursiv::ast_cast<cpp::ast::FunctionSuffix>(
                                   function->declarator->suffixes[0])
                             : nullptr;

    REQUIRE(suffix);
    REQUIRE(suffix->params.size() == 2);
    for (std::size_t i = 0; i < suffix->params.size(); ++i) {
      const auto* parameter = suffix->params[i];
      const auto* declarator = parameter->declarator;
      const auto* name =
          declarator ? cursiv::ast_cast<cpp::ast::Ident>(declarator->name)
                     : nullptr;
      REQUIRE(name);
      CHECK(name->name == (i == 0 ? "a" : "b"));
      REQUIRE(declarator->pointers.size() == 1);
      CHECK(declarator->pointers[0]->kind == "&");
      REQUIRE(!declarator->pointers[0]->memberOf);
      REQUIRE(parameter->specifiers);
      REQUIRE(parameter->specifiers->qualifiers.size() == 1);
      CHECK(parameter->specifiers->qualifiers[0] == "const");
    }
  }
  for (const auto source : {"int while;", "struct if { int value; };",
                            "enum E { for };", "int xor;"}) {
    const auto invalid =
        cursiv::test::validationHelper(language.language, source);
    CHECK(invalid.diagnostics.size() == 1);
  }
  for (const auto source : {
           "struct C { virtual void f() = false; };",
           "struct C { virtual void f() = (0); };",
           "struct C { virtual void f() = 0x0; };",
           "struct C { virtual void f() = {0}; };",
           "struct C { virtual ~C() = +0; };",
           "struct C { virtual int operator()() const = 0 + 1; };",
           "struct C { virtual int (f)() = 1; };",
           "struct C { virtual void (*f())() = true; };"}) {
    const auto invalid =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(invalid.diagnostics.size() == 1);
    CHECK(invalid.diagnostics.front().message ==
          "A pure-specifier must be exactly '= 0'.");
  }
  for (const auto source : {
           "struct C { virtual void f() = /*pure*/ 0; };",
           "struct C { virtual int (f)() = 0; };",
           "struct C { virtual void (*f())() = 0; };",
           "struct C { void (*fn)() = 0; int a[2] = {0, 1}; };",
           "struct C { int n = (0); int (*fp)() = nullptr; };",
           "struct C { C() = default; C(const C&) = delete; };"}) {
    const auto valid = cursiv::test::validationHelper(language.language, source);
    CHECK(valid.diagnostics.empty());
  }
  const auto validNames = cursiv::test::validationHelper(
      language.language,
      "int final; int override; [[gnu::const]] int function();");
  CHECK(validNames.diagnostics.empty());
  struct KeywordCase {
    const char* source;
    const cursiv::AstTypeTag* expected;
  };
  const KeywordCase keywordCases[]{
      {"auto value = int(1);",
       &cursiv::kAstTypeTag<cpp::ast::FunctionalCastExpr>},
      {"auto value = static_cast<int>(1);",
       &cursiv::kAstTypeTag<cpp::ast::NamedCastExpr>},
      {"auto value = typeid(int);",
       &cursiv::kAstTypeTag<cpp::ast::TypeidExpr>}};
  for (const auto& test : keywordCases) {
    const auto source = test.source;
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* unit =
        cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
    const auto* declaration =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<cpp::ast::Declaration>(unit->items[0])
            : nullptr;
    const auto* value = declaration && declaration->declarators.size() == 1
                            ? declaration->declarators[0]->init
                            : nullptr;
    const auto* typeidExpr = cursiv::ast_cast<cpp::ast::TypeidExpr>(value);
    const bool correctType =
        value && value->type == test.expected &&
        (!typeidExpr || (typeidExpr->type && !typeidExpr->expr));
    const auto valid =
        cursiv::test::validationHelper(language.language, source);

    REQUIRE(correctType);
    CHECK(valid.diagnostics.empty());
  }
  for (const auto source : {"int value;", "unsigned const long int value;",
                            "Widget value;", "const Widget value;"}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* unit =
        cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
    const auto* declaration =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<cpp::ast::Declaration>(unit->items[0])
            : nullptr;
    const auto* declarator = declaration && declaration->declarators.size() == 1
                                 ? declaration->declarators[0]->declarator
                                 : nullptr;
    const auto* name = declarator
                           ? cursiv::ast_cast<cpp::ast::Ident>(declarator->name)
                           : nullptr;

    REQUIRE(name);
    CHECK(name->name == "value");
  }
  for (const auto text : {"0x1p2", "0x.8p+1", "0x1.p-2", "0xA'B.C'Dp1'0f"}) {
    const auto source = std::string("double value = ") + text + ';';
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* unit =
        cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
    const auto* declaration =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<cpp::ast::Declaration>(unit->items[0])
            : nullptr;
    const auto* literal = declaration && declaration->declarators.size() == 1
                              ? cursiv::ast_cast<cpp::ast::FloatLit>(
                                    declaration->declarators[0]->init)
                              : nullptr;

    REQUIRE(literal);
    CHECK(literal->text == text);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "union U : Base { int x; };");
    const auto* unit =
        cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
    const auto* declaration =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<cpp::ast::Declaration>(unit->items[0])
            : nullptr;
    const auto* type = declaration && declaration->specifiers &&
                               declaration->specifiers->types.size() == 1
                           ? cursiv::ast_cast<cpp::ast::ClassType>(
                                 declaration->specifiers->types[0])
                           : nullptr;
    const auto invalid = cursiv::test::validationHelper(
        language.language, "struct Base {}; union U : Base { int x; };");
    const auto valid = cursiv::test::validationHelper(
        language.language,
        "struct Base {}; struct Derived : Base {}; union U { int x; };");

    REQUIRE(type);
    CHECK(type->keyword == "union");
    REQUIRE(type->bases.size() == 1);
    REQUIRE(invalid.diagnostics.size() == 1);
    CHECK(valid.diagnostics.empty());
  }
  {
    constexpr auto source = R"CPP(auto f = [x = 1] { return x; };
                                  const char* s = R"!@(raw )not" text)!@";
                                  struct A {
                                    virtual void f() = 1;
                                  };
    )CPP";
    cursiv::test::expectCleanParse(*language.language.parser, source, source);

    const auto invalid = cursiv::test::validationHelper(
        language.language, "struct A { virtual void f() = 1; };");
    const auto valid = cursiv::test::validationHelper(
        language.language, "struct A { virtual void f() = 0; };");
    REQUIRE(invalid.diagnostics.size() == 1);
    CHECK(valid.diagnostics.empty());
    const auto longRaw = cursiv::test::validationHelper(
        language.language,
        R"CPP(const char* s = R"abcdefghijklmnopq(x)abcdefghijklmnopq";)CPP");
    CHECK(longRaw.diagnostics.size() == 1);
  }

  {
    const auto rawStrings = [&](const std::vector<std::string>& pieces,
                                std::string_view separator = {}) {
      std::string source = "auto value = ";
      for (std::size_t i = 0; i < pieces.size(); ++i) {
        if (i != 0) source += separator;
        source += pieces[i];
      }
      source += ';';
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser, source, source);

      const auto* unit =
          cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
      const auto* declaration =
          unit && unit->items.size() == 1
              ? cursiv::ast_cast<cpp::ast::Declaration>(unit->items[0])
              : nullptr;
      const auto* literal = declaration && declaration->declarators.size() == 1
                                ? cursiv::ast_cast<cpp::ast::StringLit>(
                                      declaration->declarators[0]->init)
                                : nullptr;
      REQUIRE(literal);
      REQUIRE(literal->pieces.size() == pieces.size());
      for (std::size_t i = 0; i < pieces.size(); ++i)
        CHECK(literal->pieces[i] == pieces[i]);
    };
    for (const auto* text :
         {R"CPP(R""(abc)"")CPP",
          R"CPP(R"!@#$%^&*+,-./:;=(text)!@#$%^&*+,-./:;=")CPP",
          R"CPP(R"-./:;=[]{|}~?(punctuation)-./:;=[]{|}~?")CPP",
          R"CPP(R"(plain)")CPP", R"CPP(R""(##body)"")CPP", R"CPP(R"(###)")CPP",
          R"CPP(R""()"")CPP", R"CPP(R"() extension)")CPP",
          R"CPP(u8R""(abc)"")CPP"})
      rawStrings({text});
    rawStrings({R"CPP(R""(first)"")CPP", R"CPP(R""(second)"")CPP"}, " ");
    rawStrings({R"CPP(R"a(##first)a")CPP", R"CPP(R"b(##second)b")CPP"}, " ");
    for (const auto& body : {std::string(100000, 'x'), std::string(8192, '#'),
                             std::string(100000, '#')})
      rawStrings({std::string("R\"\"(") + body + ")\"\""});
    for (const auto* text :
         {R"CPP(R"(plain)"_unit)CPP", R"CPP(R""(with quote)""_unit)CPP"}) {
      const std::string source = std::string("auto value = ") + text + ';';
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser, source, source);
      const auto* unit =
          cursiv::ast_cast<cpp::ast::TranslationUnit>(result.value);
      const auto* declaration =
          unit && unit->items.size() == 1
              ? cursiv::ast_cast<cpp::ast::Declaration>(unit->items[0])
              : nullptr;
      const auto* literal = declaration && declaration->declarators.size() == 1
                                ? cursiv::ast_cast<cpp::ast::UserDefinedLit>(
                                      declaration->declarators[0]->init)
                                : nullptr;

      REQUIRE(literal);
      CHECK(literal->text == text);
    }
  }

  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      // tests/ also holds this file itself and CMakeLists.txt: the language's
      // own extension collides with the test driver's, so the driver is
      // excluded by name, not just by extension.
      if (!entry.is_regular_file() || entry.path().extension() != ".cpp" ||
          entry.path().filename() == "grammar_test.cpp")
        continue;
      ++seen;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<cpp::ast::TranslationUnit>();
      CHECK(root != nullptr);
    }
  }
  REQUIRE(seen != 0);

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "auto a = new int; auto b = new int(); auto c = new int{};");
    const auto* unit = result.valueAs<cpp::ast::TranslationUnit>();

    REQUIRE(unit);
    REQUIRE(unit->items.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) {
      const auto* declaration =
          cursiv::ast_cast<cpp::ast::Declaration>(unit->items[i]);
      const auto* value = declaration && declaration->declarators.size() == 1
                              ? cursiv::ast_cast<cpp::ast::NewExpr>(
                                    declaration->declarators[0]->init)
                              : nullptr;
      REQUIRE(value);
      CHECK(value->hasInit == (i != 0));
      CHECK(value->braced == (i == 2));
      REQUIRE(value->type);
      CHECK(!value->type->declarator);
    }
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "struct List { List(int,int); }; void consume(List); void "
        "consume(...); "
        "template<class... Ts> struct A {}; "
        "template<class... Ts> struct B : A<Ts...> {}; "
        "template<class... Ts> void unnamed(Ts*...); "
        "template<class... Ts> void f(Ts... ts) { "
        "auto l = [ts...](...) { return 0; }; consume(ts...); consume({1,2}); "
        "} "
        "template<class... Ts> void g() throw(Ts...); "
        "template<class... Bs> struct D : Bs... { D() : Bs()... {} }; "
        "int increment(int x) { return ++(int&)x; } "
        "void generic() { auto g = [](auto v) { return v; }; "
        "g.operator()<int>(1); }");

    unsigned expressions = 0, types = 0, captures = 0, initializers = 0,
             variadic = 0;
    bool cast_operand = false, brace_argument = false,
         operator_template = false;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
      if (cursiv::ast_cast<cpp::ast::PackExpansionExpr>(&node)) ++expressions;
      if (const auto* type = cursiv::ast_cast<cpp::ast::TypeId>(&node))
        types += type->packExpansion;
      if (const auto* capture = cursiv::ast_cast<cpp::ast::Capture>(&node))
        captures += capture->pack;
      if (const auto* init = cursiv::ast_cast<cpp::ast::MemInit>(&node))
        initializers += init->pack;
      if (const auto* lambda = cursiv::ast_cast<cpp::ast::LambdaExpr>(&node))
        variadic += lambda->variadic;
      if (const auto* prefix = cursiv::ast_cast<cpp::ast::PrefixExpr>(&node))
        cast_operand |= prefix->op == "++" &&
                        cursiv::ast_cast<cpp::ast::CastExpr>(prefix->operand);
      if (const auto* call = cursiv::ast_cast<cpp::ast::CallExpr>(&node))
        for (const auto* argument : call->args)
          brace_argument |=
              cursiv::ast_cast<cpp::ast::BracedInitList>(argument) != nullptr;
      if (const auto* id = cursiv::ast_cast<cpp::ast::TemplateId>(&node))
        operator_template |= cursiv::ast_cast<cpp::ast::OperatorFunctionName>(
                                 id->templateName) != nullptr;
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            self(self, child);
          });
    };
    walk(walk, *result.value);
    REQUIRE(expressions);
    REQUIRE(types >= 2);
    REQUIRE(captures);
    REQUIRE(initializers);
    REQUIRE(variadic);
    REQUIRE(cast_operand);
    REQUIRE(brace_argument);
    CHECK(operator_template);
  }
  for (const auto source :
       {"int a<:2:>; void f()<% a<:0:> = 1; %>",
        "struct N {}; template<class T> struct X {}; X<::N> x;",
        "int [[vendor::meta]] x; int y [[vendor::meta]]; "
        "void f() { [[vendor::tokens(int[2]{1,2}/2)]] return; }",
        "int \u203F; int int\u20AC;",
        "struct Bits { unsigned value [[vendor::meta]] : 3; };"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  // A name before `(` is called; a keyword type, or a type before `{`, casts.
  {
    struct Case {
      std::string_view expression;
      int calls, casts, bracedCasts;
    };
    static constexpr Case cases[] = {{"f()", 1, 0, 0},
                                     {"a::f(b, c)(d)", 2, 0, 0},
                                     {"T{a, b}", 0, 0, 1},
                                     {"T{a}(b)", 1, 0, 1},
                                     {"int(a)", 0, 1, 0},
                                     {"int{a}", 0, 0, 1},
                                     {"decltype(a)(b)(c)", 1, 1, 0},
                                     {"typename A::B(a)", 0, 1, 0}};
    for (const auto& c : cases) {
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser,
          "auto x = " + std::string(c.expression) + ";", c.expression);
      int calls = 0, casts = 0, bracedCasts = 0;
      for (const auto* node : result.nodes()) {
        calls += cursiv::ast_cast<cpp::ast::CallExpr>(node) != nullptr;
        if (const auto* cast =
                cursiv::ast_cast<cpp::ast::FunctionalCastExpr>(node))
          ++(cast->braced ? bracedCasts : casts);
      }
      CHECK(calls == c.calls);
      CHECK(casts == c.casts);
      CHECK(bracedCasts == c.bracedCasts);
    }
  }
  // A template name with arguments opens a declaration.
  {
    struct Case {
      std::string_view body;
      int declarations, calls;
    };
    static constexpr Case cases[] = {{"S<a> x;", 1, 0},
                                     {"S<a << 1 == b> x;", 1, 0},
                                     {"S<a>(x);", 1, 0},
                                     {"S<a>::x;", 1, 0}};
    for (const auto& c : cases) {
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser, "void f() { " + std::string(c.body) + " }",
          c.body);
      int declarations = 0, calls = 0;
      for (const auto* node : result.nodes()) {
        declarations +=
            cursiv::ast_cast<cpp::ast::Declaration>(node) != nullptr;
        calls += cursiv::ast_cast<cpp::ast::CallExpr>(node) != nullptr;
      }
      CHECK(declarations == c.declarations);
      CHECK(calls == c.calls);
    }
  }
  const auto templates = [&](std::string_view source) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    int count = 0;
    for (const auto* node : result.nodes())
      count += cursiv::ast_cast<cpp::ast::TemplateId>(node) != nullptr;
    return count;
  };
  // The first '>' outside brackets closes a template argument list.
  for (const auto source :
       {"S<a == b> x;", "S<a != b> x;", "S<a & b> x;", "S<a ^ b> x;",
        "S<a | b> x;", "S<a && b> x;", "S<a || b> x;", "A<1 xor 2> a;",
        "S<a && b + 1> x;", "S<c ? 1 : a == b> x;",
        "void f() { S<a << 1 == b> x; }",
        "std::vector<std::enable_if_t<a == b>> v;",
        "bool v = std::integral_constant<bool, a && b>();",
        "auto v = std::integral_constant<bool, a == b>{};",
        "template<class T, std::enable_if_t<A<T>::v && B<T>::v>* = nullptr> "
        "void f();"})
    CHECK(templates(source) > 0);
  // A '>' followed by an operand stays a comparison.
  for (const auto source :
       {"bool v = x < 0 || x > (w - 1);", "bool v = x < 0 || x > -1;",
        "bool v = i < n && j > *p;", "bool v = i < n && j > &k;",
        "bool v = i < n || j > ++k;", "bool v = x < lo || x > hi;",
        "void f() { if (x < 0 || x > (w - 1)) {} }"})
    CHECK(templates(source) == 0);
  // No bare '>' belongs to a template argument or a parameter default.
  CHECK(templates("void f(vector<A> a, vector <B> b);") == 2);
  for (const auto source : {"template<bool B = a && b> struct S {};",
                            "template<int N = a == b> struct S {};",
                            "template<bool = a || b> struct S;"})
    CHECK(templates(source) == 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("cpp_grammar_test");
}
