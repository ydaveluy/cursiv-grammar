#include <bit>
#include <functional>
#include <string>
#include <unordered_set>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "prolog/CoreServices.hpp"
#include "prolog/ast.hpp"
#include "reader_cases.hpp"

namespace {

bool ownsAll(const cursiv::ParseResult& result,
             const cursiv::AstReflection& reflection,
             const cursiv::AstNode* parent) {
  std::unordered_set<const cursiv::AstNode*> reached;
  bool parents = true;
  std::function<void(const cursiv::AstNode&, const cursiv::AstNode*)> visit =
      [&](const auto& node, const auto* expected) {
        parents &= node.parent == expected;
        if (!reached.insert(&node).second) {
          parents = false;
          return;
        }
        reflection.visitProperties(
            node, [&](auto, auto, auto& child) { visit(child, &node); });
      };
  if (result.value) visit(*result.value, parent);
  return parents && reached.size() == result.nodes().size();
}
}  // namespace

namespace {

// namespace
void the_examples_parse() {
  namespace a = prolog::ast;
  auto language = cursiv::createLanguage<prolog::PrologCoreServices,
                                         prolog::PrologSharedCoreServices,
                                         prolog::install_core_module>();
  {
    const std::string source =
        "f(1_ /* outer ' /* inner */ outer */ 2,0x1_ % line\n f,16'f_ /* gap "
        "*/ f). tag{[]:1,'[]':2}.";
    cursiv::Document document(
        cursiv::TextDocument::create("file:///native.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    auto* p = document.parseResult.valueAs<a::PText>();
    auto* call = p && p->items.size() == 2
                     ? cursiv::ast_cast<a::CompoundTerm>(p->items[0]->term)
                     : nullptr;
    auto* dict = p && p->items.size() == 2
                     ? cursiv::ast_cast<a::DictTerm>(p->items[1]->term)
                     : nullptr;
    CHECK(document.parseResult.accepted && !document.parseRecovered() &&
          document.parseResult.diagnostics.empty() && call &&
          call->args.size() == 3 && dict && dict->entries.size() == 2);
    if (call && call->args.size() == 3) {
      const char* expected[] = {"12", "31", "255"};
      for (unsigned i = 0; i < 3; ++i) {
        auto* n = cursiv::ast_cast<a::IntegerTerm>(call->args[i]);
        CHECK(n && n->value == expected[i]);
      }
    }
    if (dict && dict->entries.size() == 2) {
      CHECK(cursiv::ast_cast<a::NilTerm>(dict->entries[0]->key) &&
            cursiv::ast_cast<a::AtomTerm>(dict->entries[1]->key));
    }
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  for (auto path :
       {CURSIV_EXAMPLE1, CURSIV_CONSTRUCTS, CURSIV_EXAMPLE_DIR "/assoc.pl",
        CURSIV_EXAMPLE_DIR "/lists.pl"}) {
    auto source = cursiv::test::readFile(path);
    cursiv::test::expectCleanParse(*language.language.parser, source, path);
  }
  // SWI read_term/3 distinguishes adjacent functor parentheses from the
  // parenthesised operand of a prefix operator, including after comments.
  for (std::string_view op :
       {"-", "+", "\\", "\\+", ":-", "?-", "$", "discontiguous", "dynamic",
        "volatile", "thread_local", "initialization", "thread_initialization",
        "module_transparent", "multifile", "meta_predicate", "public",
        "table"}) {
    const std::string source = std::string(op) + "(a,b). " + std::string(op) +
                               " (a,b). " + std::string(op) +
                               " /*comment*/(a,b).";
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///functor.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered() &&
          document.parseResult.diagnostics.empty());
    auto root = cursiv::ast_cast<a::PText>(document.parseResult.value);
    CHECK(root && root->items.size() == 3);
    if (root && root->items.size() == 3) {
      auto call = cursiv::ast_cast<a::CompoundTerm>(root->items[0]->term);
      CHECK(call && call->functor == op && call->args.size() == 2);
      if (call && call->args.size() == 2) {
        const auto& cst = document.parseResult.cst();
        const auto& span = cst[call->cstNodeId];
        CHECK(span.begin == 0 && span.end == op.size() + 5);
        for (unsigned i = 0; i < 2; ++i) {
          const auto& arg = cst[call->args[i]->cstNodeId];
          CHECK(arg.begin == op.size() + 1 + 2 * i && arg.end == arg.begin + 1);
        }
      }
      for (unsigned i = 1; i < 3; ++i) {
        auto prefix = cursiv::ast_cast<a::UnaryTerm>(root->items[i]->term);
        auto group =
            prefix ? cursiv::ast_cast<a::BracedTerm>(prefix->operand) : nullptr;
        auto comma =
            group ? cursiv::ast_cast<a::BinaryTerm>(group->inner) : nullptr;
        CHECK(prefix && prefix->op == op && comma && comma->op == ",");
      }
    }
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    CHECK(ownsAll(document.parseResult, *language.language.astReflection,
                  &document));
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  {
    const std::string source =
        "f('a·b', 'A·b', Àname, àname, ªname, µname, ºname, λname, Αname, "
        "a·name).";
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    auto root = cursiv::ast_cast<a::PText>(result.value);
    auto call = root && root->items.size() == 1
                    ? cursiv::ast_cast<a::CompoundTerm>(root->items[0]->term)
                    : nullptr;
    CHECK(call && call->args.size() == 10);
    if (call && call->args.size() == 10) {
      for (unsigned i : {0u, 1u, 3u, 4u, 5u, 6u, 7u, 9u})
        CHECK(cursiv::ast_cast<a::AtomTerm>(call->args[i]) != nullptr);
      for (unsigned i : {2u, 8u})
        CHECK(cursiv::ast_cast<a::VariableTerm>(call->args[i]) != nullptr);
      auto first = cursiv::ast_cast<a::AtomTerm>(call->args[0]);
      const auto& span = result.cst()[call->args[0]->cstNodeId];
      CHECK(first && first->value == "a·b" && span.begin == 2 && span.end == 8);
    }
    CHECK(ownsAll(result, *language.language.astReflection, nullptr));
  }
  for (const std::string source : {"f(a·b).", "f(A·b).", "f(\u0085name)."}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///identifier.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  {
    const std::string source =
        "f(a;b,c,a->b,c:-d,:- e,dynamic a,a|b). "
        "[a;b,c|d;e]. tag{k:a|b}. $a.b. $a**b.";
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///argument-operators.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered() &&
          document.parseResult.diagnostics.empty());
    auto root = cursiv::ast_cast<a::PText>(document.parseResult.value);
    CHECK(root && root->items.size() == 5);
    if (root && root->items.size() == 5) {
      auto call = cursiv::ast_cast<a::CompoundTerm>(root->items[0]->term);
      CHECK(call && call->args.size() == 7);
      if (call && call->args.size() == 7) {
        for (auto [at, op] :
             {std::pair{0u, ";"}, {2u, "->"}, {3u, ":-"}, {6u, "|"}}) {
          auto binary = cursiv::ast_cast<a::BinaryTerm>(call->args[at]);
          CHECK(binary && binary->op == op);
        }
        for (auto [at, op] : {std::pair{4u, ":-"}, {5u, "dynamic"}}) {
          auto unary = cursiv::ast_cast<a::UnaryTerm>(call->args[at]);
          CHECK(unary && unary->op == op);
        }
      }
      auto list = cursiv::ast_cast<a::ListTerm>(root->items[1]->term);
      auto tail = list ? cursiv::ast_cast<a::BinaryTerm>(list->tail) : nullptr;
      CHECK(list && list->items.size() == 2 && tail && tail->op == ";");
      auto dict = cursiv::ast_cast<a::DictTerm>(root->items[2]->term);
      auto value =
          dict && dict->entries.size() == 1
              ? cursiv::ast_cast<a::BinaryTerm>(dict->entries[0]->value)
              : nullptr;
      CHECK(value && value->op == "|");
      for (unsigned i : {3u, 4u}) {
        auto binary = cursiv::ast_cast<a::BinaryTerm>(root->items[i]->term);
        auto dollar =
            binary ? cursiv::ast_cast<a::UnaryTerm>(binary->left) : nullptr;
        CHECK(binary && dollar && dollar->op == "$" &&
              binary->op == (i == 3 ? "." : "**"));
      }
    }
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    CHECK(ownsAll(document.parseResult, *language.language.astReflection,
                  &document));
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  {
    const std::string source = "-a^b. -2^2. - 2^2. f().";
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    auto root = cursiv::ast_cast<a::PText>(result.value);
    CHECK(root && root->items.size() == 4);
    if (root && root->items.size() == 4) {
      auto sign = cursiv::ast_cast<a::UnaryTerm>(root->items[0]->term);
      auto power =
          sign ? cursiv::ast_cast<a::BinaryTerm>(sign->operand) : nullptr;
      CHECK(sign && sign->op == "-" && power && power->op == "^");
      auto negativePower =
          cursiv::ast_cast<a::BinaryTerm>(root->items[1]->term);
      auto number = negativePower
                        ? cursiv::ast_cast<a::IntegerTerm>(negativePower->left)
                        : nullptr;
      CHECK(number && number->value == "-2");
      auto spaced = cursiv::ast_cast<a::UnaryTerm>(root->items[2]->term);
      CHECK(spaced && cursiv::ast_cast<a::BinaryTerm>(spaced->operand));
      auto zero = cursiv::ast_cast<a::CompoundTerm>(root->items[3]->term);
      CHECK(zero && zero->functor == "f" && zero->args.empty());
    }
  }
  {
    const std::string source =
        R"(f('a', a, "x\u03bb\x0\z", `ab`, 16'ff, 0'λ, 1e3, 1.2e-3, 1r2).)";
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    auto root = cursiv::ast_cast<a::PText>(result.value);
    auto call = root && root->items.size() == 1
                    ? cursiv::ast_cast<a::CompoundTerm>(root->items[0]->term)
                    : nullptr;
    CHECK(call && call->args.size() == 9);
    if (call && call->args.size() == 9) {
      auto quoted = cursiv::ast_cast<a::AtomTerm>(call->args[0]);
      auto bare = cursiv::ast_cast<a::AtomTerm>(call->args[1]);
      CHECK(quoted && bare && quoted->value == "a" && bare->value == "a");
      auto string = cursiv::ast_cast<a::StringTerm>(call->args[2]);
      CHECK(string && string->value == std::string_view("xλ\0z", 5));
      auto hex = cursiv::ast_cast<a::IntegerTerm>(call->args[4]);
      auto character = cursiv::ast_cast<a::IntegerTerm>(call->args[5]);
      CHECK(hex && hex->value == "255" && character &&
            character->value == "955");
      auto codes = cursiv::ast_cast<a::CodeListTerm>(call->args[3]);
      CHECK(codes && codes->value == "ab");
      auto rational = cursiv::ast_cast<a::RationalTerm>(call->args[8]);
      CHECK(rational && rational->text == "1r2");
      auto exponent = cursiv::ast_cast<a::FloatTerm>(call->args[6]);
      CHECK(exponent && exponent->value == 1000.0);
    }
  }

  {
    const std::string source = "f(1.25NaN, 1.5NaN, -1.75NaN).";
    auto result = language.language.parser->parse(source, cursiv::kNoCancel);
    auto root = cursiv::ast_cast<a::PText>(result.value);
    auto call = root && root->items.size() == 1
                    ? cursiv::ast_cast<a::CompoundTerm>(root->items[0]->term)
                    : nullptr;
    CHECK(call && call->args.size() == 3);
    if (call && call->args.size() == 3) {
      const std::uint64_t bits[] = {
          0x7ff8000000000000ULL, 0x7ff8000000000000ULL, 0x7ff8000000000000ULL};
      for (unsigned i = 0; i < 3; ++i) {
        auto value = cursiv::ast_cast<a::FloatTerm>(call->args[i]);
        CHECK(value && std::bit_cast<std::uint64_t>(value->value) == bits[i]);
      }
    }
  }
  {
    const std::string source = "f([](), '[]'()).";
    auto result = language.language.parser->parse(source, cursiv::kNoCancel);
    auto root = cursiv::ast_cast<a::PText>(result.value);
    auto call = root && root->items.size() == 1
                    ? cursiv::ast_cast<a::CompoundTerm>(root->items[0]->term)
                    : nullptr;
    CHECK(call && call->args.size() == 2);
    if (call && call->args.size() == 2) {
      auto nil = cursiv::ast_cast<a::CompoundTerm>(call->args[0]);
      auto atom = cursiv::ast_cast<a::CompoundTerm>(call->args[1]);
      CHECK(nil && atom && nil->nilFunctor && !atom->nilFunctor &&
            nil->functor == "[]" && atom->functor == "[]");
    }
  }
  for (const auto& fixture : readerCases) {
    const std::string source = fixture.source;
    cursiv::Document document(
        cursiv::TextDocument::create("file:///reader.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered() &&
          document.parseResult.diagnostics.empty());
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    CHECK(ownsAll(document.parseResult, *language.language.astReflection,
                  &document));
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  for (const auto source : {"{}{}.", "!{a:1}.", ";{a:1}.", "|{a:1}."}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///dict-tag.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  for (const auto source : {"'{}'{a:1}.", "'!'{a:1}.", "+{a:1}.", "table{a:1}.",
                            "1_/*r'*/2r3_/*quote'*/4."}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///dict-tag.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered() &&
          diagnostics.empty());
  }
  struct InvalidCase {
    const char* source;
    const char* code;
  };
  const InvalidCase invalid[] = {
      {"f(1.0NaN).", "prolog.float-nan"},
      {"a**b**c.", "prolog.operator-clash"},
      {"a** -b.", "prolog.operator-clash"},
      {"a=b=c.", "prolog.operator-clash"},
      {"dynamic dynamic a.", "prolog.operator-clash"},
      {R"(f('\q').)", "prolog.escape"},
      {R"(f('\uD800').)", "prolog.escape"},
      {"f(1r0).", "prolog.rational"},
      {"f(37'z).", "prolog.integer"},
      {"f([a|b,c]).", "prolog.list-tail"},
      {"f([a|b|c]).", "prolog.list-tail"},
      {"f([a|b;c,d]).", "prolog.list-tail"},
      {"tag{a:1,a:2}.", "prolog.dict-key"},
      {"tag{[]:1,[]:2}.", "prolog.dict-key"},
      {"tag{X:1}.", "prolog.dict-key"},
      {"f (a).", "prolog.functor-gap"},
      {"f(1e309).", "prolog.float-range"},
      {"f(١2).", "prolog.integer"},
      {"f(0b102).", "prolog.integer"},
  };
  for (const auto& fixture : invalid) {
    const std::string source = fixture.source;
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///invalid.pl", "prolog", 0, source));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered() &&
          document.parseResult.diagnostics.empty());
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    bool found = false;
    for (const auto& d : diagnostics) {
      if (d.code && d.code->isString() && d.code->string() == fixture.code &&
          d.range.begin < d.range.end && d.range.end <= source.size())
        found = true;
    }
    CHECK(found);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("prolog_grammar_test");
}
