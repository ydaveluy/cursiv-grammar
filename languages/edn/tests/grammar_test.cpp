// The grammar end to end: every corpus file under example/ parses clean, a
// handful of accept/refuse probes pin the token boundaries, and one small,
// construct-rich document is walked down to its scalars.

#include <filesystem>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "edn/CoreServices.hpp"
#include "edn/ast.hpp"

namespace {

namespace ast = edn::ast;
namespace fs = std::filesystem;

bool clean(const cursiv::ParseResult& r) {
  return r.accepted && !r.cst().recovered();
}

template <class T>
T* as(ast::Value* v) {
  return v != nullptr && v->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(v)
                                                            : nullptr;
}
template <class T>
T* as(const ast::Val& v) {
  auto* const* n = std::get_if<ast::Value*>(&v);
  return n != nullptr ? as<T>(*n) : nullptr;
}

}  // namespace

void reader_values(const cursiv::Parser& parser) {
  const std::string scalars = R"edn([:nil :true :false :123 :foo/bar
    1.0M 1e3M 1. -2.5E-2M "A\n\u0042\uD83D\uDE00\101Z"] )edn";
  const auto scalar_result = cursiv::test::expectCleanParse(parser, scalars);
  CHECK(clean(scalar_result));
  const auto* scalar_doc = scalar_result.valueAs<ast::Program>();
  auto* values = scalar_doc && scalar_doc->values.size() == 1
                     ? as<ast::Vector>(scalar_doc->values[0])
                     : nullptr;
  CHECK(values && values->items.size() == 10);
  if (values && values->items.size() == 10) {
    const char* names[] = {"nil", "true", "false", "123", "foo/bar"};
    for (std::size_t i = 0; i < std::size(names); ++i) {
      const auto* keyword = as<ast::Keyword>(values->items[i]);
      CHECK(keyword && keyword->name == names[i]);
    }
    const char* numbers[] = {"1.0M", "1e3M", "1.", "-2.5E-2M"};
    for (std::size_t i = 0; i < std::size(numbers); ++i) {
      const auto* number = as<ast::Number>(values->items[i + 5]);
      CHECK(number && number->text == numbers[i]);
    }
    const auto* text = std::get_if<std::string>(&values->items[9]);
    CHECK(text && *text == "A\nB😀AZ");
  }
  const std::string source = "{#_ :skip :k #_ 1 2 #_ :tail}";
  const auto parsed = cursiv::test::expectCleanParse(parser, source);
  const auto* doc = parsed.valueAs<ast::Program>();
  const auto* map =
      doc && doc->values.size() == 1 ? as<ast::Map>(doc->values[0]) : nullptr;
  CHECK(clean(parsed) && map && map->entries.size() == 1 &&
        map->discards.size() == 2);
  if (map && map->entries.size() == 1) {
    const auto* key = as<ast::Keyword>(map->entries[0]->key);
    const auto* value = as<ast::Number>(map->entries[0]->value);
    CHECK(key && key->name == "k" && value && value->text == "2" &&
          map->entries[0]->discards.size() == 1);
  }
  const std::string nested = "#_ #_ 1 2 3";
  const auto nested_result = parser.parse(nested, cursiv::kNoCancel);
  const auto* nested_doc = nested_result.valueAs<ast::Program>();
  CHECK(clean(nested_result) && nested_doc && nested_doc->values.size() == 2);
  if (nested_doc && nested_doc->values.size() == 2) {
    const auto* discard = as<ast::Discard>(nested_doc->values[0]);
    const auto* consumed = discard ? as<ast::Number>(discard->value) : nullptr;
    const auto* kept = as<ast::Number>(nested_doc->values[1]);
    CHECK(discard && discard->discards.size() == 1 && consumed &&
          consumed->text == "2" && kept && kept->text == "3");
  }
  const std::string namespace_source = "#:foo{:a 1 :_/b 2}";
  const auto namespaced = parser.parse(namespace_source, cursiv::kNoCancel);
  const auto* namespace_doc = namespaced.valueAs<ast::Program>();
  const auto* namespace_map = namespace_doc && namespace_doc->values.size() == 1
                                  ? as<ast::Map>(namespace_doc->values[0])
                                  : nullptr;
  CHECK(clean(namespaced) && namespace_map &&
        namespace_map->namespace_ == "foo" &&
        namespace_map->entries.size() == 2);
}

void native_reader_constraints(const edn::EdnCoreServices& services) {
  const auto& parser = *services.parser;
  for (const char* source :
       {"1abc", "1+2", "1.0Mfoo", "\\newlineX", "# foo 1", R"("\c")"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!clean(result) || !result.diagnostics.empty());
  }
  for (const char* source : {"foo:", "::foo", ":foo::bar", R"("\400")"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, R"("\377")");
    const auto* document = result.valueAs<ast::Program>();
    const auto* value = document && document->values.size() == 1
                            ? std::get_if<std::string>(&document->values[0])
                            : nullptr;
    CHECK(clean(result) && value && *value == "ÿ");
  }
  for (const auto& [source, code] :
       {std::pair{"{:a 1 :a 2}", "edn.duplicate-key"},
        std::pair{"#:foo{:a 1 :foo/a 2}", "edn.duplicate-key"},
        std::pair{"#{:a #_ :discard :a}", "edn.duplicate-element"},
        std::pair{"\\o400", "edn.character"},
        std::pair{"\\uD800", "edn.character"}}) {
    cursiv::Document document(
        cursiv::TextDocument::create("memory:edn", "edn", 0, source));
    document.language = &services;
    document.parseResult = parser.parse(source, cursiv::kNoCancel);
    const auto diagnostics = services.documentValidator->validateDocument(
        document, cursiv::kNoCancel);
    CHECK(clean(document.parseResult) &&
          document.parseResult.diagnostics.empty());
    CHECK(diagnostics.size() == 1 && diagnostics[0].code &&
          diagnostics[0].code->isString() &&
          diagnostics[0].code->string() == code);
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<edn::EdnCoreServices, edn::EdnSharedCoreServices,
                             edn::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  reader_values(parser);
  native_reader_constraints(language.language);

  const fs::path exampleDir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  bool sawAny = false;
  for (const fs::path& dir : {exampleDir, fs::path(CURSIV_TEST_DIR)}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".edn")
        continue;
      sawAny = true;
      const std::string text = cursiv::test::readFile(entry.path().string());
      const cursiv::ParseResult r = cursiv::test::expectCleanParse(
          parser, text, entry.path().filename().string());
      REQUIRE(clean(r));

      CHECK(r.value->type == &cursiv::kAstTypeTag<ast::Program>);
    }
  }
  CHECK(sawAny);

  // Token-boundary probes.
  CHECK(clean(parser.parse("nil true false 1 1.0 :kw sym", cursiv::kNoCancel)));
  {
    // `nil` is a whole word: `nilfoo` is one symbol, not the keyword nil
    // followed by a dangling `foo`.
    const cursiv::ParseResult r = parser.parse("nilfoo", cursiv::kNoCancel);
    CHECK(clean(r));
    ast::Program* prog =
        r.value != nullptr &&
                r.value->type == &cursiv::kAstTypeTag<ast::Program>
            ? static_cast<ast::Program*>(r.value)
            : nullptr;
    ast::Symbol* sym = prog != nullptr && prog->values.size() == 1
                           ? as<ast::Symbol>(prog->values[0])
                           : nullptr;
    CHECK(sym != nullptr && sym->name == "nilfoo");
  }
  CHECK(!clean(parser.parse("[1 2", cursiv::kNoCancel)));
  CHECK(clean(
      parser.parse("nil ; a comment, then a newline\n", cursiv::kNoCancel)));
  CHECK(clean(parser.parse("[1, 2, 3]", cursiv::kNoCancel)));
  CHECK(clean(parser.parse("{:a 1 :b 2}", cursiv::kNoCancel)));
  CHECK(clean(parser.parse("+5 -3 +foo -bar .5", cursiv::kNoCancel)));
  {
    // `+5` ties a Number and a Symbol reading at the same length; this
    // port breaks the tie toward the number, the terminal declared first.
    const cursiv::ParseResult r = parser.parse("+5", cursiv::kNoCancel);
    ast::Program* prog =
        r.value != nullptr &&
                r.value->type == &cursiv::kAstTypeTag<ast::Program>
            ? static_cast<ast::Program*>(r.value)
            : nullptr;
    CHECK(prog != nullptr && prog->values.size() == 1 &&
          as<ast::Number>(prog->values[0]) != nullptr);
  }

  // A small, construct-rich document, walked to its scalars.
  {
    const cursiv::ParseResult r = cursiv::test::expectCleanParse(
        parser,
        "[:keyword :keyword/with-namespace symbol symbol/with-namespace "
        "nil true false \"string literal\" 1 1N 1.0 5M \\A "
        "#tagged \"value\" #tagged/with-namespace \"value\" "
        "#{\"some\" \"set\"} {\"some\" \"map\"} (\"a\" \"list\" \"of\" "
        "\"things\")]");
    CHECK(clean(r));
    ast::Program* prog =
        r.value != nullptr &&
                r.value->type == &cursiv::kAstTypeTag<ast::Program>
            ? static_cast<ast::Program*>(r.value)
            : nullptr;
    CHECK(prog != nullptr && prog->values.size() == 1);
    ast::Vector* vec = prog != nullptr && !prog->values.empty()
                           ? as<ast::Vector>(prog->values[0])
                           : nullptr;
    // Each tag and its value form a single element.
    CHECK(vec != nullptr && vec->items.size() == 18);
    if (vec != nullptr && vec->items.size() == 18) {
      ast::Keyword* kw = as<ast::Keyword>(vec->items[0]);
      CHECK(kw != nullptr);
      if (kw != nullptr) {
        CHECK(kw->name == "keyword");
      }
      ast::Keyword* nskw = as<ast::Keyword>(vec->items[1]);
      if (nskw != nullptr) {
        CHECK(nskw->name == "keyword/with-namespace");
      }
      ast::Symbol* sym = as<ast::Symbol>(vec->items[2]);
      CHECK(sym != nullptr && sym->name == "symbol");
      CHECK(std::holds_alternative<std::monostate>(vec->items[4]));
      CHECK(std::holds_alternative<bool>(vec->items[5]) &&
            std::get<bool>(vec->items[5]));
      CHECK(std::holds_alternative<bool>(vec->items[6]) &&
            !std::get<bool>(vec->items[6]));
      CHECK(std::holds_alternative<std::string>(vec->items[7]) &&
            std::get<std::string>(vec->items[7]) == "string literal");
      ast::Number* intLit = as<ast::Number>(vec->items[8]);
      CHECK(intLit != nullptr && intLit->text == "1");
      ast::Number* bigint = as<ast::Number>(vec->items[9]);
      CHECK(bigint != nullptr && bigint->text == "1N");
      ast::Number* floatLit = as<ast::Number>(vec->items[10]);
      CHECK(floatLit != nullptr && floatLit->text == "1.0");
      ast::Number* bigdec = as<ast::Number>(vec->items[11]);
      CHECK(bigdec != nullptr && bigdec->text == "5M");
      ast::Character* ch = as<ast::Character>(vec->items[12]);
      CHECK(ch != nullptr && ch->text == "A");
      ast::Tag* tag = as<ast::Tag>(vec->items[13]);
      CHECK(tag != nullptr && tag->name == "tagged");
      CHECK(tag && std::holds_alternative<std::string>(tag->value) &&
            std::get<std::string>(tag->value) == "value");
      ast::Tag* nstag = as<ast::Tag>(vec->items[14]);
      CHECK(nstag != nullptr && nstag->name == "tagged/with-namespace");
      ast::Set* set = as<ast::Set>(vec->items[15]);
      CHECK(set != nullptr && set->items.size() == 2);
      ast::Map* map = as<ast::Map>(vec->items[16]);
      CHECK(map != nullptr && map->entries.size() == 1);
      ast::List* list = as<ast::List>(vec->items[17]);
      CHECK(list != nullptr && list->items.size() == 4);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("edn_grammar_test");
}
