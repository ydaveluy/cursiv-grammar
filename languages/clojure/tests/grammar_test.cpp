// The smoke test of the language: parse every document under example/ and
// check the tree.

#include <filesystem>
#include <iterator>
#include <string>
#include <vector>

#include "clojure/CoreServices.hpp"
#include "clojure/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"

namespace {

// No RTTI in the AST: a node is identified by its tag, not a dynamic_cast.
template <class T>
const T* as(const clojure::ast::Form* form) {
  if (form == nullptr || form->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(form);
}

void reader_values(const cursiv::Parser& parser) {
  namespace ast = clojure::ast;
  const std::string literals =
      R"clj([+1 +1.25 1. 16rff -0xFF -0xFFN \uABCD \o101 ##Inf ##-Inf ##NaN])clj";
  const auto numbers = cursiv::test::expectCleanParse(parser, literals);
  const auto* file = numbers.valueAs<ast::File>();
  const auto* values = file && file->forms.size() == 1
                           ? as<ast::VectorForm>(file->forms[0])
                           : nullptr;

  REQUIRE(values);
  REQUIRE(values->items.size() == 11);
  REQUIRE(as<ast::RadixLit>(values->items[3]));
  REQUIRE(as<ast::CharLit>(values->items[6]));
  REQUIRE(as<ast::CharLit>(values->items[7]));
  REQUIRE(as<ast::FloatLit>(values->items[8]));
  const std::string source = R"clj(["A\n\u0042" #"\d+\\w"])clj";
  const auto parsed = parser.parse(source, cursiv::kNoCancel);
  const auto* doc = parsed.valueAs<ast::File>();
  const auto* vector = doc && doc->forms.size() == 1
                           ? as<ast::VectorForm>(doc->forms[0])
                           : nullptr;
  REQUIRE(vector);
  REQUIRE(vector->items.size() == 2);
  const auto* text = as<ast::StringLit>(vector->items[0]);
  const auto* regex = as<ast::RegexForm>(vector->items[1]);
  REQUIRE(text);
  CHECK(text->text == "A\nB");
  REQUIRE(regex);
  REQUIRE(regex->pattern);
  CHECK(regex->pattern->text == R"(\d+\\w)");
  const std::string metadata = "#^:private foo";
  const auto meta_result = parser.parse(metadata, cursiv::kNoCancel);
  const auto* meta_doc = meta_result.valueAs<ast::File>();
  const auto* meta = meta_doc && meta_doc->forms.size() == 1
                         ? as<ast::MetaDataForm>(meta_doc->forms[0])
                         : nullptr;
  const auto* key = meta ? as<ast::Keyword>(meta->meta) : nullptr;
  const auto* target = meta ? as<ast::Symbol>(meta->form) : nullptr;
  REQUIRE(key);
  CHECK(key->name == "private");
  REQUIRE(target);
  CHECK(target->text == "foo");
  const std::string forms = "foo;tail\nbar foo'bar foo#bar foo%bar";
  const auto symbols = parser.parse(forms, cursiv::kNoCancel);
  const auto* symbol_doc = symbols.valueAs<ast::File>();
  REQUIRE(symbol_doc);
  REQUIRE(symbol_doc->forms.size() == 5);
  const char* expected[] = {"foo", "bar", "foo'bar", "foo#bar", "foo%bar"};
  for (std::size_t i = 0; i < std::size(expected); ++i) {
    const auto* symbol = as<ast::Symbol>(symbol_doc->forms[i]);
    REQUIRE(symbol);
    CHECK(symbol->text == expected[i]);
  }
  const std::string map_source = "{#_ :skip :k #_ 1 2}";
  const auto maps = parser.parse(map_source, cursiv::kNoCancel);
  const auto* map_doc = maps.valueAs<ast::File>();
  const auto* map = map_doc && map_doc->forms.size() == 1
                        ? as<ast::MapForm>(map_doc->forms[0])
                        : nullptr;
  REQUIRE(map);
  REQUIRE(map->entries.size() == 1);
  REQUIRE(map->discards.size() == 1);
  REQUIRE(map->entries[0]->discards.size() == 1);
  REQUIRE(as<ast::LongLit>(map->entries[0]->value));
  CHECK(as<ast::LongLit>(map->entries[0]->value)->text == "2");
  const std::string quote_source = "' #_ 1 2 #_ #_ 3 4 5";
  const auto quoted = parser.parse(quote_source, cursiv::kNoCancel);
  const auto* quote_doc = quoted.valueAs<ast::File>();
  const auto* quote = quote_doc && quote_doc->forms.size() == 3
                          ? as<ast::QuoteForm>(quote_doc->forms[0])
                          : nullptr;
  const auto* outer = quote_doc && quote_doc->forms.size() == 3
                          ? as<ast::DiscardForm>(quote_doc->forms[1])
                          : nullptr;
  REQUIRE(quote);
  REQUIRE(quote->discards.size() == 1);
  REQUIRE(as<ast::LongLit>(quote->form));
  CHECK(as<ast::LongLit>(quote->form)->text == "2");
  REQUIRE(outer);
  REQUIRE(outer->discards.size() == 1);
  REQUIRE(as<ast::LongLit>(outer->form));
  CHECK(as<ast::LongLit>(outer->form)->text == "4");
  const std::string namespaced = "#:: {:a 1} [#?@(:clj [1 2])]";
  const auto conditional = cursiv::test::expectCleanParse(parser, namespaced);
  bool auto_namespace = false, splicing = false;
  for (const auto* node : conditional.nodes()) {
    if (const auto* m = cursiv::ast_cast<ast::MapForm>(node))
      auto_namespace = m->autoNamespace && m->entries.size() == 1;
    if (const auto* c = cursiv::ast_cast<ast::ConditionalForm>(node))
      splicing = c->splicing && c->form;
  }
  CHECK(auto_namespace && splicing);
}

void native_reader(const clojure::ClojureCoreServices& services) {
  namespace ast = clojure::ast;
  const std::string source =
      R"clj(#! native hashbang comment
["\377" "\uD834\uDD1E" %foo %0 #+foo bar #=(+ 1 2) 077 077N 36r1N])clj";
  const auto parsed = cursiv::test::expectCleanParse(*services.parser, source);
  const auto* file = parsed.valueAs<ast::File>();
  const auto* vector = file && file->forms.size() == 1
                           ? as<ast::VectorForm>(file->forms[0])
                           : nullptr;

  REQUIRE(vector);
  REQUIRE(vector->items.size() == 9);
  const auto* octal = as<ast::StringLit>(vector->items[0]);
  const auto* unicode = as<ast::StringLit>(vector->items[1]);
  const auto* percent = as<ast::Symbol>(vector->items[2]);
  const auto* zero = as<ast::Symbol>(vector->items[3]);
  const auto* dispatch = as<ast::DispatchForm>(vector->items[4]);
  const auto* eval = as<ast::EvalForm>(vector->items[5]);
  REQUIRE(octal);
  CHECK(octal->text == "\xc3\xbf");
  REQUIRE(unicode);
  CHECK(unicode->text == "\xf0\x9d\x84\x9e");
  REQUIRE(percent);
  CHECK(percent->text == "%foo");
  REQUIRE(zero);
  CHECK(zero->text == "%0");
  REQUIRE(dispatch);
  REQUIRE(dispatch->tag);
  CHECK(dispatch->tag->text == "+foo");
  REQUIRE(as<ast::Symbol>(dispatch->form));
  CHECK(as<ast::Symbol>(dispatch->form)->text == "bar");
  REQUIRE(eval);
  REQUIRE(as<ast::ListForm>(eval->form));
  REQUIRE(as<ast::LongLit>(vector->items[6]));
  REQUIRE(as<ast::BignLit>(vector->items[7]));
  REQUIRE(as<ast::RadixLit>(vector->items[8]));
  const std::string keyword_source = "[:foo ::bar :person/name]";
  const auto keywords =
      cursiv::test::expectCleanParse(*services.parser, keyword_source);
  const auto* keyword_file = keywords.valueAs<ast::File>();
  const auto* keyword_vector = keyword_file && keyword_file->forms.size() == 1
                                   ? as<ast::VectorForm>(keyword_file->forms[0])
                                   : nullptr;
  const auto* resolved = keyword_vector && keyword_vector->items.size() == 3
                             ? as<ast::Keyword>(keyword_vector->items[1])
                             : nullptr;

  REQUIRE(resolved);
  REQUIRE(resolved->macro);
  CHECK(resolved->name == "bar");
  // Java whitespace preserves NBSP, figure space and narrow NBSP in symbols.
  const std::string whitespace =
      "[foo\u00a0bar foo\u2007bar foo\u202fbar foo\x1c"
      "bar]";
  const auto spaces =
      cursiv::test::expectCleanParse(*services.parser, whitespace);
  const auto* spaces_file = spaces.valueAs<ast::File>();
  const auto* words = spaces_file && spaces_file->forms.size() == 1
                          ? as<ast::VectorForm>(spaces_file->forms[0])
                          : nullptr;

  REQUIRE(words);
  REQUIRE(words->items.size() == 5);
  REQUIRE(as<ast::Symbol>(words->items[0]));
  CHECK(as<ast::Symbol>(words->items[0])->text == "foo\u00a0bar");
  for (const char* invalid :
       {"0b101", "5L", "100n", "09", "42foo", "1Nfoo", "1/0", "02r10",
        "##Infabc", ":::bar", R"clj(\foobar)clj", R"clj(\o400)clj",
        R"clj(\uD800)clj", R"clj("\v")clj", R"clj("\x41")clj",
        R"clj("\400")clj", R"clj("\12x")clj", ": foo", "#: {:a 1}"}) {
    const auto result = services.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const char* invalid : {"1r0", "37r0", "2r102", "2r101N"}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:clojure-native", "clojure", 0, invalid));
    document.language = &services;
    document.parseResult = services.parser->parse(invalid, cursiv::kNoCancel);
    const auto diagnostics = services.documentValidator->validateDocument(
        document, cursiv::kNoCancel);
    REQUIRE(document.parseResult.accepted);
    REQUIRE(!document.parseResult.cst().recovered());
    REQUIRE(diagnostics.size() == 1);
    REQUIRE(diagnostics[0].code);
    CHECK(*diagnostics[0].code == "clojure.radix");
  }
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<clojure::ClojureCoreServices,
                             clojure::ClojureSharedCoreServices,
                             clojure::install_core_module>();
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
  reader_values(*language.language.parser);
  native_reader(language.language);

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "[22/7 1.0M]");

    bool ratio = false, decimal = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<clojure::ast::RatioLit>(node))
        ratio |= value->text == "22/7";
      if (const auto* value = cursiv::ast_cast<clojure::ast::DecimalLit>(node))
        decimal |= value->text == "1.0M";
    }
    REQUIRE(ratio);
    CHECK(decimal);
  }

  // Every document under example/ parses clean: no recovery, no diagnostics,
  // and the root is a File. metadata.clj and reader-macros.clj live beside
  // this test, not in the corpus.
  std::vector<std::filesystem::path> paths;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".clj")
        paths.push_back(entry.path());

  REQUIRE(!paths.empty());

  // The text of every document stays alive for the whole run: every
  // string_view in a tree points into it.
  std::vector<std::string> texts;
  texts.reserve(paths.size());
  std::vector<cursiv::ParseResult> results;
  results.reserve(paths.size());

  for (const auto& path : paths) {
    texts.push_back(cursiv::test::readFile(path.string()));
    cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, texts.back());

    REQUIRE(result.value->type == &cursiv::kAstTypeTag<clojure::ast::File>);
    results.push_back(std::move(result));
  }

  // The corpus sample: `(ns helloworld.core)` then a `defn` with a doc
  // string, an empty param vector and a call.
  const clojure::ast::File* sample = nullptr;
  for (std::size_t i = 0; i < paths.size(); ++i)
    if (paths[i].filename() == "example1.clj")
      sample = static_cast<const clojure::ast::File*>(results[i].value);
  REQUIRE(sample != nullptr);
  REQUIRE(sample->forms.size() == 2);

  const auto* ns_form = as<clojure::ast::ListForm>(sample->forms[0]);
  REQUIRE(ns_form != nullptr);
  REQUIRE(ns_form->items.size() == 2);
  const auto* ns_sym = as<clojure::ast::Symbol>(ns_form->items[1]);
  REQUIRE(ns_sym != nullptr);
  CHECK(ns_sym->text == "helloworld.core");

  const auto* defn_form = as<clojure::ast::ListForm>(sample->forms[1]);
  REQUIRE(defn_form != nullptr);
  REQUIRE(defn_form->items.size() == 5);
  const auto* doc = as<clojure::ast::StringLit>(defn_form->items[2]);
  // A converter that silently mis-decoded the string would still pass a
  // structural check: read the text back.
  REQUIRE(doc != nullptr);
  CHECK(doc->text == "I can say 'Hello World'.");
  const auto* params = as<clojure::ast::VectorForm>(defn_form->items[3]);
  REQUIRE(params != nullptr);
  CHECK(params->items.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("clojure_grammar_test");
}
