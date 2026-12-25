// The smoke test of the language: parse every file under example/, the way a
// workspace would.

#include <algorithm>
#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "java/CoreServices.hpp"
#include "java/UnicodeEscapeTranslator.hpp"
#include "java/ast.hpp"
#include "java/generated/Java/Module.hpp"
#include "literal_dimension_cases.hpp"
#include "native_followup_cases.hpp"
#include "unicode_input_cases.hpp"

namespace {

// Observe the translator's output apart from the token grammar. Expectations
// come from the real javac UnicodeReader, including parity and malformed input.
class InputSpy final : public cursiv::Parser {
 public:
  explicit InputSpy(std::string& seen)
      : seen(seen), lexical(java::generated::Java::createParser()) {}
  const cursiv::Grammar& getGrammar() const noexcept override {
    return lexical->getGrammar();
  }
  cursiv::ParseResult parse(std::string_view text,
                            const cursiv::CancellationToken&) const override {
    seen.assign(text);
    cursiv::ParseResult result{cursiv::Cst(text)};
    result.bindGrammar(getGrammar());
    return result;
  }

 private:
  std::string& seen;
  std::unique_ptr<cursiv::Parser> lexical;
};

bool clean(const cursiv::ParseResult& result) {
  return result.accepted && !result.cst().recovered() &&
         result.diagnostics.empty() && result.value;
}

constexpr std::string_view kUri = "file:///T.java";

void unicode_regressions() {
  std::string seen;
  cursiv::SharedCoreServices spyShared;
  cursiv::CoreServices spyLanguage(spyShared);
  spyLanguage.parser = std::make_unique<InputSpy>(seen);
  spyLanguage.sourceTranslator =
      std::make_unique<java::UnicodeEscapeTranslator>();
  const auto spy = [&](std::string_view text) {
    return cursiv::parseDocumentText(spyLanguage, kUri, text,
                                     cursiv::kNoCancel);
  };
  for (const auto& test : unicode_input_cases) {
    const auto result = spy(test.input);
    CHECK(seen == test.output);
    REQUIRE(result.diagnostics.size() == test.diagnostics);
    CHECK(result.cst().text() == test.input);
  }
  const auto language = cursiv::createLanguage<java::JavaCoreServices,
                                               java::JavaSharedCoreServices,
                                               java::install_core_module>();
  const auto& parser = *language.language.parser;
  const auto read = [&](std::string_view text,
                        const cursiv::CancellationToken& token =
                            cursiv::kNoCancel) {
    return cursiv::parseDocumentText(language.language, kUri, text, token);
  };
  const auto lexical = java::generated::Java::createParser();
  const struct {
    std::string_view source, name;
  } classes[] = {
      {R"(cl\u0061ss T {})", "T"},
      {R"(\uu0063lass \u0054 {})", "T"},
      {R"(\u002f\u002a comment \u002a\u002f class T {})", "T"},
      {R"(// comment\u000aclass T {})", "T"},
      {R"(class \u00E9 {})", "é"},
      {R"(class \uD835\uDC9C {})", "𝒜"},
      {"class \\u٠٠٤١ {}", "A"},
      {"class \\u００４１ {}", "A"},
  };
  for (const auto& test : classes) {
    const auto result = read(test.source);
    const java::ast::ClassDecl* decl = nullptr;
    for (auto* node : result.nodes())
      if (const auto* c = cursiv::ast_cast<java::ast::ClassDecl>(node))
        decl = c;
    REQUIRE(clean(result));
    REQUIRE(decl);
    CHECK(decl->name == test.name);
    CHECK(result.cst().text() == test.source);
    REQUIRE(result.cst().grammar() != nullptr);
    const auto observed = spy(test.source);
    const auto decoded = lexical->parse(seen, cursiv::kNoCancel);
    REQUIRE(result.cst().size() == decoded.cst().size());
    CHECK(result.cst().entryRoot() == decoded.cst().entryRoot());
    bool name = false;
    for (cursiv::NodeId id = 0; id < result.cst().size(); ++id) {
      const auto& n = result.cst()[id];
      CHECK(n.engine() == decoded.cst()[id].engine());
      CHECK(n.subtreeSize == decoded.cst()[id].subtreeSize);
      CHECK(result.cst().grammar()->recordRule(n) ==
            decoded.cst().grammar()->recordRule(decoded.cst()[id]));
      CHECK(result.cst().grammar()->recordProperty(n) ==
            decoded.cst().grammar()->recordProperty(decoded.cst()[id]));
      REQUIRE(n.begin <= n.end);
      REQUIRE(n.end <= test.source.size());
      REQUIRE(!id || n.end >= result.cst()[id - 1].end);
      if (result.cst().grammar()->recordWrites(n, "name") &&
          result.cst().text(id).find('\\') != std::string_view::npos)
        name = true;
    }
    CHECK(test.source.find("class \\") == std::string_view::npos || name);
  }
  const struct {
    std::string_view source, text;
    bool character;
  } literals[] = {
      {R"(class T { String s="\u0041"; })", "\"A\"", false},
      {R"(class T { String s="\\u0041"; })", R"("\\u0041")", false},
      {R"(class T { String s="\u005cn"; })", R"("\n")", false},
      {R"(class T { String s="\uD835\uDC9C"; })", "\"𝒜\"", false},
      {R"(class T { String s="\uD800"; })", R"("\uD800")", false},
      {R"(class T { char c='\uDC00'; })", R"('\uDC00')", true},
      {R"(class T { char c='\s'; })", R"('\s')", true},
      {R"(class T { String s="\s"; })", R"("\s")", false},
  };
  for (const auto& test : literals) {
    const auto result = read(test.source);
    bool found = false;
    for (auto* node : result.nodes()) {
      if (const auto* c = cursiv::ast_cast<java::ast::CharLit>(node))
        found |= test.character && c->text == test.text;
      if (const auto* s = cursiv::ast_cast<java::ast::StringLit>(node))
        found |= !test.character && s->text == test.text;
    }
    REQUIRE(clean(result));
    CHECK(found);
  }
  // Results own their translated buffers, including SSO, after both a second
  // parse and destruction of the service/parser, and across move assignment.
  const std::string shortSource = R"(class \u0054{})";
  cursiv::ParseResult retained = [&] {
    const auto temporary = cursiv::createLanguage<java::JavaCoreServices,
                                                  java::JavaSharedCoreServices,
                                                  java::install_core_module>();
    auto first = cursiv::parseDocumentText(temporary.language, kUri,
                                           shortSource, cursiv::kNoCancel);
    const auto second = cursiv::parseDocumentText(
        temporary.language, kUri, R"(class \u0055{})", cursiv::kNoCancel);
    return first;
  }();
  cursiv::ParseResult moved;
  const auto* const firstNode =
      retained.nodes().empty() ? nullptr : retained.nodes().front();
  moved = std::move(retained);
  REQUIRE(firstNode != nullptr);
  REQUIRE(!moved.nodes().empty());
  CHECK(moved.nodes().front() == firstNode);
  bool alive = false;
  for (auto* node : moved.nodes())
    if (const auto* c = cursiv::ast_cast<java::ast::ClassDecl>(node))
      alive = c->name == "T";
  REQUIRE(clean(moved));
  REQUIRE(alive);
  REQUIRE(moved.cst().owned().size() == moved.nodes().size());
  if (moved.references) {
    moved.references->reset();
    REQUIRE(!moved.references->anyUnresolved());
  }

  const std::string plain = "class T {  }";
  const std::string escaped = R"(cl\u0061ss T {  })";
  const auto a = read(plain), b = read(escaped);
  const auto atA = cursiv::TextOffset(plain.find("  ") + 1);
  const auto atB = cursiv::TextOffset(escaped.find("  ") + 1);
  std::vector<cursiv::NextFeature> expected, actual, partial;
  parser.nextFeaturesAt(a.cst(), atA, atA, expected, cursiv::kNoCancel);
  parser.nextFeaturesAt(b.cst(), atB, atB, actual, cursiv::kNoCancel);
  REQUIRE(!expected.empty());
  CHECK(expected == actual);
  parser.nextFeaturesAt(b.cst(), 4, 4, partial, cursiv::kNoCancel);
  CHECK(partial.empty());

  const std::string broken = R"(class \u00E9 { int x = ; })";
  const auto repaired = read(broken);
  REQUIRE(!repaired.diagnostics.empty());
  for (const auto& d : repaired.diagnostics) {
    REQUIRE(d.begin <= d.end);
    REQUIRE(d.end <= broken.size());
    CHECK(d.begin >= broken.find('{'));
  }
  const auto malformed = read(R"(class \u00g1 {})");
  REQUIRE(!std::none_of(malformed.diagnostics.begin(),
                        malformed.diagnostics.end(), [](const auto& d) {
                          return d.message == "Malformed Java Unicode escape" &&
                                 d.begin == 6 && d.end == 10;
                        }));
  cursiv::CancellationTokenSource cancelled;
  cancelled.request_stop();
  try {
    const auto ignored = read(R"(class \u0054 {})", cancelled.get_token());
    CHECK(!"Unicode cancellation expected");
    return;
  } catch (const cursiv::OperationCancelled&) {
  }
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<java::JavaCoreServices,
                               java::JavaSharedCoreServices,
                               java::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "class T { Object x = new int[1][][]; }");

    bool found = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* a = cursiv::ast_cast<java::ast::NewArrayExpr>(node))
        found = a->dimensions.size() == 3 && a->dimensions[0]->size &&
                !a->dimensions[1]->size && !a->dimensions[2]->size;
    }
    CHECK(found);
  }

  const auto language = cursiv::createLanguage<java::JavaCoreServices,
                                               java::JavaSharedCoreServices,
                                               java::install_core_module>();
  REQUIRE(java_native_followup::run(language));

  {
    const auto valid = cursiv::test::validationHelper(
        language.language,
        "class T { void f(T this) {} static void g(int x) {} }");
    const auto invalid = cursiv::test::validationHelper(
        language.language, "class T { static void f(T this) {} }");
    CHECK(valid.diagnostics.empty());
    REQUIRE(invalid.diagnostics.size() == 1);
    REQUIRE(invalid.diagnostics.front().code);
    REQUIRE(invalid.diagnostics.front().code->isString());
    CHECK(invalid.diagnostics.front().code->string() == "java.static-receiver");
  }

  java_literal_dimension_cases(*language.language.parser);

  // Each annotation is named after what owns it: a declaration, a type, or a
  // parameter or variable. An assignment is a value only in parentheses, and
  // `var` is no type.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        R"java(@Decl(x = 1) public @Decl @interface N {
  @Decl public a.@Type T e() default {@Var, 1};
  final @Decl int k = 1;
}
@Decl record R(@Var T c, @Var int @Var... d) {
  @Decl R {}
  @Decl private R(@Var T p) { this(p, 1); record.f(p).g(); super.h(yield); }
  @Decl static T[] f(@Var final a.sealed.T p) throws @Type E {}
  @Decl <@Var X extends @Type T> @Type T g(@Type R this) {
    @Var T<@Type U> x = (@Type T) new @Type T[1];
    for (@Var int i : x) try (@Var T r = x) {} catch (@Var E e) {}
  }
})java");
    std::size_t declarations = 0, types = 0, calls = 0, args = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* a = cursiv::ast_cast<java::ast::Annotation>(node)) {
        const bool declared =
            cursiv::ast_cast<java::ast::Declaration>(a->parent) != nullptr;
        const bool typed =
            cursiv::ast_cast<java::ast::TypeRef>(a->parent) != nullptr;
        CHECK((a->name == "Decl") == declared);
        CHECK((a->name == "Type") == typed);
        declarations += declared;
        types += typed;
      }
      if (const auto* c = cursiv::ast_cast<java::ast::CallExpr>(node)) {
        ++calls;
        args += c->args.size();
      }
    }
    CHECK(declarations == 9);
    CHECK(types == 8);
    CHECK(calls == 4);
    CHECK(args == 4);
    for (const std::string_view valid :
         {"@A(x = 1) class T {}", "@A(x = y == 1) class T {}",
          "@A((x = 1)) class T {}", "@A(() -> 1) class T {}"})
      CHECK(clean(language.language.parser->parse(valid, cursiv::kNoCancel)));
    for (const std::string_view invalid :
         {"@A(x = y = 1) class T {}", "@A(x += 1) class T {}",
          "@A(x[0] = 1) class T {}", "class T { F f = (var... x) -> 1; }",
          "class T { F f = (record... x) -> 1; }"})
      CHECK(
          !clean(language.language.parser->parse(invalid, cursiv::kNoCancel)));
  }

  // Empty declarations read one way: a long run stays linear.
  {
    const std::string run(10000, ';');
    const struct {
      std::string source;
      std::size_t imports, types;
    } units[] = {
        {run, 0, 0},
        {"package p;;" + run + "import a.B;" + run + "import c.D;" + run +
             "class A {}" + run + "class B {}" + run,
         2, 2},
    };
    for (const auto& unit : units) {
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser, unit.source);
      const auto* root = result.valueAs<java::ast::CompilationUnit>();
      REQUIRE(root);
      REQUIRE(root->imports.size() == unit.imports);
      CHECK(root->types.size() == unit.types);
    }
    CHECK(!clean(language.language.parser->parse("class A {} import a.B;",
                                                 cursiv::kNoCancel)));
  }

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".java")
        continue;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      // Read as the document at this path, through the language's translator.
      const cursiv::ParseResult result = cursiv::parseDocumentText(
          language.language, cursiv::pathToFileUri(entry.path().string()), text,
          cursiv::kNoCancel);
      // `recovered()` is set when the parser had to repair the input to keep
      // going: a clean document leaves it false.
      REQUIRE(!result.cst().recovered());

      const auto* const root = result.valueAs<java::ast::CompilationUnit>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  REQUIRE(count != 0);

  for (const std::string_view modifiers :
       {"static transitive", "transitive static"}) {
    const std::string source =
        "module m { requires " + std::string(modifiers) + " dependency; }";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const java::ast::RequiresDirective* requirement = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* directive =
              cursiv::ast_cast<java::ast::RequiresDirective>(node))
        requirement = directive;
    }

    REQUIRE(requirement);
    REQUIRE(requirement->modifiers.size() == 2);
    CHECK(requirement->module_ == "dependency");
    CHECK(requirement->modifiers[0] ==
          modifiers.substr(0, modifiers.find(' ')));
    CHECK(requirement->modifiers[1] ==
          modifiers.substr(modifiers.find(' ') + 1));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  unicode_regressions();
  the_examples_parse();
  return cursiv::test::report("java_grammar_test");
}
