#pragma once
#include <iterator>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pcre/ast.hpp"
namespace pcre_audit {
template <class Language>
void modern_cases(const Language& language) {
  namespace ast = pcre::ast;
  const auto& parser = *language.language.parser;

  struct Case {
    std::string_view name, source;
  };
  constexpr Case valid[] = {
      {"empty.pcre", R"PC()PC"},
      {"readback.pcre", R"PC(a(?<year>\d{4})b*|c)PC"},
      {"numeric-backref.pcre", R"PC((a)\1)PC"},
      {"relative-backref.pcre", R"PC((a)\g-1)PC"},
      {"unicode-capture.pcre", R"PC((*UTF)(?<α>a)\k<α>)PC"},
      {"empty-quote-quantifier.pcre", R"PC(a\Q\E+)PC"},
      {"empty-callout-string.pcre", R"PC((?C'')a)PC"},
      {"numeric-octal.pcre", R"PC(\11)PC"},
      {"class-numeric.pcre", R"PC([\1])PC"},
      {"hex-one.pcre", R"PC(\x4)PC"},
      {"hex-brace-one.pcre", R"PC(\x{4})PC"},
      {"octal-brace-one.pcre", R"PC(\o{7})PC"},
      {"code-spaces.pcre", R"PC(\x{ 41 }\o{	101 })PC"},
      {"named-code.pcre", R"PC((*UTF)\N{U+41})PC"},
      {"unicode-code-bound.pcre", R"PC((*UCP)(*UTF)\x{10ffff}[\o{400}])PC"},
      {"byte-code-bound.pcre", R"PC(\x{ff}[\o{377}])PC"},
      {"open-quote.pcre", R"PC(\Qabc)PC"},
      {"quoted-quantifier.pcre", R"PC(\Qab\E+)PC"},
      {"class-quoted-range.pcre", R"PC([\Qab\E-z])PC"},
      {"comment-quantifier.pcre", R"PC(a(?#note)+)PC"},
      {"comment-lazy.pcre", R"PC(a+(?#note)?)PC"},
      {"empty-comment.pcre", R"PC((?#)a)PC"},
      {"short-property.pcre", R"PC(\pLx)PC"},
      {"negative-short-property.pcre", R"PC(\PLx)PC"},
      {"script-property.pcre", R"PC((*UTF)\p{scx:Greek}+)PC"},
      {"loose-property.pcre", R"PC(\p{ a s c i i })PC"},
      {"class-property.pcre", R"PC([\p{sc:Latin}])PC"},
      {"missing-min.pcre", R"PC(a{,2})PC"},
      {"range-spaces.pcre", R"PC(a{ 1,	2 }?)PC"},
      {"literal-brace.pcre", R"PC(a{word})PC"},
      {"literal-empty-brace.pcre", R"PC(a{})PC"},
      {"scoped-off.pcre", R"PC((?-i:Ab))PC"},
      {"reset-options.pcre", R"PC((?i)(?^:Ab))PC"},
      {"no-auto-capture.pcre", R"PC((?n)(a)(?<b>b))PC"},
      {"ascii-options.pcre", R"PC((?aT:a))PC"},
      {"branch-reset.pcre", R"PC((?|(a)|(b))\1)PC"},
      {"conditional-empty.pcre", R"PC((a)?(?(1)|b))PC"},
      {"define-empty.pcre", R"PC((?(DEFINE))a)PC"},
      {"mark-text.pcre", R"PC((*MARK:hello-world text)a)PC"},
      {"callout-string.pcre", R"PC(a(?C'hello''world')b)PC"},
      {"callout-brace.pcre", R"PC(a(?C{a}}b)c})b)PC"},
      {"callout-number.pcre", R"PC((?C7)a)PC"},
      {"callout-zero.pcre", R"PC((?C)a)PC"},
      {"non-atomic-lookahead.pcre", R"PC((?*a)a)PC"},
      {"non-atomic-lookbehind.pcre", R"PC(a(?<*a))PC"},
      {"long-lookahead.pcre", R"PC((*pla:a)a)PC"},
      {"long-nonatomic.pcre", R"PC((*napla:a)a)PC"},
      {"long-atomic.pcre", R"PC((*atomic:a)a)PC"},
      {"class-posix.pcre", R"PC([a[:^digit:]z])PC"},
      {"class-bracket-range.pcre", R"PC([]-a])PC"},
      {"class-dash.pcre", R"PC([a-])PC"},
      {"depth-option.pcre", R"PC((*LIMIT_DEPTH=10)a)PC"},
      {"heap-option.pcre", R"PC((*LIMIT_HEAP=10)a)PC"},
      {"notempty-option.pcre", R"PC((*NOTEMPTY)a)PC"},
  };
  for (const auto& entry : valid) {
    auto result =
        cursiv::test::expectCleanParse(parser, entry.source, entry.source);

    std::unordered_set<const cursiv::AstNode*> reachable;
    bool parents = true;
    auto walk = [&](auto&& self, const cursiv::AstNode* node,
                    const cursiv::AstNode* parent) {
      if (!node || !reachable.insert(node).second) {
        parents = false;
        return;
      }
      if (node->parent != parent) parents = false;
      auto visit = [&](const auto& values) {
        for (auto child : values) self(self, child, node);
      };
      if (auto x = cursiv::ast_cast<ast::Pcre>(node)) {
        if (x->pattern) self(self, x->pattern, node);
      }
      if (auto x = cursiv::ast_cast<ast::Alternation>(node)) visit(x->branches);
      if (auto x = cursiv::ast_cast<ast::Sequence>(node)) visit(x->items);
      if (auto x = cursiv::ast_cast<ast::CharacterClass>(node)) visit(x->atoms);
      if (auto x = cursiv::ast_cast<ast::CharacterClassRange>(node)) {
        if (x->from) self(self, x->from, node);
        if (x->to) self(self, x->to, node);
      }
      if (auto x = cursiv::ast_cast<ast::Quantified>(node)) {
        if (x->operand) self(self, x->operand, node);
        visit(x->annotations);
      }
      if (auto x = cursiv::ast_cast<ast::Group>(node)) {
        if (x->body) self(self, x->body, node);
      }
      if (auto x = cursiv::ast_cast<ast::ConditionalPattern>(node)) {
        if (x->conditionNode) self(self, x->conditionNode, node);
        if (x->thenBranch) self(self, x->thenBranch, node);
        if (x->elseBranch) self(self, x->elseBranch, node);
      }
    };
    walk(walk, result.value, nullptr);
    CHECK(parents && reachable.size() == result.nodes().size());
  }
  auto parse = [&](std::string_view source) {
    auto result = cursiv::test::expectCleanParse(parser, source);

    return result;
  };
  auto sequence =
      [](const cursiv::ParseResult& result) -> const ast::Sequence* {
    auto root = cursiv::ast_cast<ast::Pcre>(result.value);
    return root && root->pattern && root->pattern->branches.size() == 1
               ? root->pattern->branches[0]
               : nullptr;
  };
  auto item = [&](const cursiv::ParseResult& result,
                  std::size_t index) -> const cursiv::AstNode* {
    auto seq = sequence(result);
    return seq && index < seq->items.size() ? seq->items[index] : nullptr;
  };
  auto literal = [](const cursiv::AstNode* node, std::string_view text) {
    auto value = cursiv::ast_cast<ast::Literal>(node);
    return value && value->text == text;
  };
  {
    auto result = parse(R"PC(\pLx\PLy)PC");
    auto first = cursiv::ast_cast<ast::CharacterType>(item(result, 0));
    auto third = cursiv::ast_cast<ast::CharacterType>(item(result, 2));
    CHECK(sequence(result) && sequence(result)->items.size() == 4 && first &&
          first->text == "\\pL" && third && third->text == "\\PL" &&
          literal(item(result, 1), "x") && literal(item(result, 3), "y"));
  }
  {
    auto result = parse(R"PC(\Qab\E+)PC");
    auto repeat = cursiv::ast_cast<ast::Quantified>(item(result, 1));
    CHECK(sequence(result) && sequence(result)->items.size() == 2 &&
          literal(item(result, 0), "a") && repeat &&
          literal(repeat->operand, "b") &&
          repeat->kind == ast::QuantifierKind::plus);
    CHECK(repeat && repeat->operand->parent == repeat &&
          repeat->parent == sequence(result));
  }
  {
    auto result = parse(R"PC([\Qab\E-z])PC");
    auto cls = cursiv::ast_cast<ast::CharacterClass>(item(result, 0));
    auto range = cls && cls->atoms.size() == 2
                     ? cursiv::ast_cast<ast::CharacterClassRange>(cls->atoms[1])
                     : nullptr;
    CHECK(cls && cls->atoms.size() == 2 && literal(cls->atoms[0], "a") &&
          range && literal(range->from, "b") && literal(range->to, "z"));
    CHECK(range && range->parent == cls && range->from->parent == range &&
          range->to->parent == range);
  }
  // A dash makes a range before a literal and is a literal everywhere else.
  for (auto [source, from, to, atoms] :
       {std::tuple{R"PC([a-z-])PC", "a", "z", 2U},
        {R"PC([a--b])PC", "a", "-", 2U},
        {R"PC([]-a-z])PC", "]", "a", 3U},
        {R"PC([--\]])PC", "-", "\\]", 1U},
        {R"PC([a-\N{U+7a}])PC", "a", "\\N{U+7a}", 1U}}) {
    auto result = parse(source);
    auto cls = cursiv::ast_cast<ast::CharacterClass>(item(result, 0));
    auto range = cls && cls->atoms.size() == atoms
                     ? cursiv::ast_cast<ast::CharacterClassRange>(cls->atoms[0])
                     : nullptr;
    CHECK(range && literal(range->from, from) && literal(range->to, to));
  }
  // A set after a dash is never the start of a range end.
  for (auto source :
       {R"PC([a-z-[:alpha:])PC", R"PC([a--[:alpha:])PC", R"PC([a-z-\p{x]})PC"})
    CHECK(!parser.parse(source, cursiv::kNoCancel).diagnostics.empty());
  for (auto source :
       {R"PC([a-])PC", R"PC([a-\pL])PC", R"PC([a-[:alpha:]])PC",
        R"PC([a-[:^alpha:]])PC", R"PC([a-\N])PC", R"PC([a-\E])PC"}) {
    auto result = parse(source);
    auto cls = cursiv::ast_cast<ast::CharacterClass>(item(result, 0));
    CHECK(cls && cls->atoms.size() >= 2 && literal(cls->atoms[0], "a") &&
          literal(cls->atoms[1], "-"));
  }
  {
    auto result = parse(R"PC((?:a)(?i:b)(?^:c)(d))PC");
    for (std::size_t i = 0; i != 4; ++i) {
      auto group = cursiv::ast_cast<ast::Group>(item(result, i));
      CHECK(group &&
            group->kind == (i == 3 ? ast::GroupKind::capturing
                                   : ast::GroupKind::non_capturing) &&
            group->onFlags == (i == 1 ? "i" : "") &&
            group->resetFlags == (i == 2) && group->body->branches.size() == 1);
    }
  }
  // A brace is a literal where it opens no count.
  for (auto source :
       {R"PC(a{})PC", R"PC(a{,}?)PC", R"PC(a{2,x})PC", R"PC((?x: a { ))PC"}) {
    auto result = parse(source);
    auto group = cursiv::ast_cast<ast::Group>(item(result, 0));
    auto items = group ? group->body->branches[0] : sequence(result);
    CHECK(items && items->items.size() >= 2 && literal(items->items[0], "a") &&
          literal(items->items[1], "{"));
  }
  for (auto [source, from, to] : {std::tuple{"a{2}", 2, 0},
                                  {"a{ 2 , }", 2, 0},
                                  {"a{,3}+", 0, 3},
                                  {"a{2,3}", 2, 3}}) {
    auto result = parse(source);
    auto count = cursiv::ast_cast<ast::Quantified>(item(result, 0));
    CHECK(count && literal(count->operand, "a") &&
          count->kind == ast::QuantifierKind::range && count->from == from &&
          count->to.value_or(0) == to);
  }
  for (auto source : {"a(?#note)+", "a+(?#note)?", "a(?#first)(?#second)+"}) {
    auto result = parse(source);
    auto repeat = cursiv::ast_cast<ast::Quantified>(item(result, 0));
    CHECK(sequence(result) && sequence(result)->items.size() == 1 && repeat &&
          literal(repeat->operand, "a") &&
          repeat->kind == ast::QuantifierKind::plus);
    auto note = repeat && !repeat->annotations.empty()
                    ? cursiv::ast_cast<ast::Comment>(repeat->annotations[0])
                    : nullptr;
    CHECK(note && note->parent == repeat &&
          (note->text == "note" || note->text == "first"));
    if (std::string_view(source) == "a+(?#note)?")
      CHECK(repeat && repeat->mode == ast::QuantifierMode::lazy);
  }
  {
    auto result = parse(R"PC(a\Q\E+)PC");
    auto repeat = cursiv::ast_cast<ast::Quantified>(item(result, 0));
    auto boundary =
        repeat && repeat->annotations.size() == 1
            ? cursiv::ast_cast<ast::QuoteBoundary>(repeat->annotations[0])
            : nullptr;
    CHECK(repeat && literal(repeat->operand, "a") && boundary &&
          boundary->text == "\\Q\\E" && boundary->parent == repeat);
  }
  {
    auto result = parse(R"PC(\x4\x{4}\o{7}\x{ 41 }\o{ 101 })PC");
    constexpr std::string_view spellings[] = {"\\x4", "\\x{4}", "\\o{7}",
                                              "\\x{ 41 }", "\\o{ 101 }"};
    CHECK(sequence(result) &&
          sequence(result)->items.size() == std::size(spellings));
    for (std::size_t i = 0; i < std::size(spellings); ++i)
      CHECK(literal(item(result, i), spellings[i]));
  }
  {
    auto result = parse("a{,2}b{ 1,\t2 }?");
    auto first = cursiv::ast_cast<ast::Quantified>(item(result, 0));
    auto second = cursiv::ast_cast<ast::Quantified>(item(result, 1));
    CHECK(first && first->from == 0 && first->hasComma && first->to == 2 &&
          literal(first->operand, "a"));
    CHECK(second && second->from == 1 && second->to == 2 && second->hasComma &&
          second->mode == ast::QuantifierMode::lazy &&
          literal(second->operand, "b"));
  }
  {
    auto result = parse("(?-i:Ab)(?^:c)(?n)(?<name>d)");
    auto first = cursiv::ast_cast<ast::Group>(item(result, 0));
    auto second = cursiv::ast_cast<ast::Group>(item(result, 1));
    auto option = cursiv::ast_cast<ast::OptionSetting>(item(result, 2));
    auto named = cursiv::ast_cast<ast::Group>(item(result, 3));
    CHECK(first && first->kind == ast::GroupKind::non_capturing &&
          first->onFlags.empty() && first->offFlags == "i" &&
          !first->resetFlags);
    CHECK(second && second->resetFlags &&
          second->kind == ast::GroupKind::non_capturing &&
          second->onFlags.empty() && second->offFlags.empty());
    CHECK(option && option->text == "n" && named && named->name == "name" &&
          named->kind == ast::GroupKind::named_angle);
  }
  {
    auto result = parse(R"PC((a)\1\g-1\11[\1])PC");
    auto numeric = cursiv::ast_cast<ast::Backreference>(item(result, 1));
    auto relative = cursiv::ast_cast<ast::Backreference>(item(result, 2));
    auto ambiguous = cursiv::ast_cast<ast::NumericEscape>(item(result, 3));
    auto cls = cursiv::ast_cast<ast::CharacterClass>(item(result, 4));
    CHECK(numeric && numeric->number == 1 && numeric->sign.empty());
    CHECK(relative && relative->number == 1 && relative->sign == "-");
    CHECK(ambiguous && ambiguous->text == "\\11");
    CHECK(cls && cls->atoms.size() == 1 && literal(cls->atoms[0], "\\1"));
  }
  {
    auto result = parse("a(?C'hello''world')(?C{a}}b)c})(?C'')(?C7)(?C)b");
    auto a = cursiv::ast_cast<ast::Callout>(item(result, 1));
    auto b = cursiv::ast_cast<ast::Callout>(item(result, 2));
    auto empty = cursiv::ast_cast<ast::Callout>(item(result, 3));
    auto number = cursiv::ast_cast<ast::Callout>(item(result, 4));
    auto absent = cursiv::ast_cast<ast::Callout>(item(result, 5));
    CHECK(a && a->stringArgument && a->text == "hello'world" && !a->number);
    CHECK(b && b->stringArgument && b->text == "a}b)c");
    CHECK(empty && empty->stringArgument && empty->text.empty() &&
          !empty->number);
    CHECK(number && number->number == 7 && !number->stringArgument && absent &&
          !absent->number && !absent->stringArgument);
  }
  {
    auto result =
        parse("(*MARK:hello-world text)(*pla:a)(?*b)(?<*c)(*atomic:d)");
    auto mark = cursiv::ast_cast<ast::BacktrackingControl>(item(result, 0));
    auto ahead = cursiv::ast_cast<ast::Group>(item(result, 1));
    auto nonatomic = cursiv::ast_cast<ast::Group>(item(result, 2));
    auto behind = cursiv::ast_cast<ast::Group>(item(result, 3));
    auto atomic = cursiv::ast_cast<ast::Group>(item(result, 4));
    CHECK(mark && mark->verb == "MARK" && mark->hasName &&
          mark->name == "hello-world text");
    CHECK(ahead && ahead->kind == ast::GroupKind::lookahead && nonatomic &&
          nonatomic->kind == ast::GroupKind::non_atomic_lookahead && behind &&
          behind->kind == ast::GroupKind::non_atomic_lookbehind && atomic &&
          atomic->kind == ast::GroupKind::atomic);
  }
  {
    auto result = parse("(a)?(?(1)|b)(?(DEFINE))");
    auto condition = cursiv::ast_cast<ast::ConditionalPattern>(item(result, 1));
    auto define = cursiv::ast_cast<ast::ConditionalPattern>(item(result, 2));
    CHECK(condition && condition->conditionText == "1" &&
          condition->thenBranch && condition->thenBranch->items.empty() &&
          condition->elseBranch && condition->elseBranch->items.size() == 1 &&
          literal(condition->elseBranch->items[0], "b"));
    CHECK(define && define->conditionText == "DEFINE" && define->thenBranch &&
          define->thenBranch->items.empty() && !define->elseBranch);
  }
  {
    auto result = parse(R"PC((a)\g<1>\g'1'\g<-1>\g'-1')PC");
    for (std::size_t i = 1; i <= 4; ++i) {
      const auto* call =
          cursiv::ast_cast<ast::SubroutineReference>(item(result, i));
      CHECK(call && call->number == 1 && call->group.refText.empty() &&
            call->sign == (i <= 2 ? "" : "-") &&
            call->parent == sequence(result));
    }
  }
  {
    auto result = parse(R"PC((?<x>a)\g{ x }\k{ x })PC");
    for (std::size_t i = 1; i <= 2; ++i) {
      const auto* call = cursiv::ast_cast<ast::Backreference>(item(result, i));
      CHECK(call && call->group.refText == "x" && !call->number &&
            call->parent == sequence(result));
    }
  }
  auto validate = [&](std::string source, std::string_view code,
                      std::string_view fragment) {
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///audit.pcre", "pcre", 0, std::move(source)));
    document.language = &language.language;
    document.parseResult =
        parser.parse(document.textDocument().getText(), cursiv::kNoCancel);
    CHECK(document.parseResult.accepted && !document.parseRecovered());
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    if (code.empty()) {
      CHECK(diagnostics.empty());
      return;
    }
    unsigned count = 0;
    for (const auto& diagnostic : diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == code) {
        ++count;
        if (!fragment.empty()) {
          CHECK(diagnostic.range.begin ==
                document.textDocument().getText().find(fragment));
        }
      }
    }
    CHECK(count == 1);
  };
  for (const char* source : {"(?J)(?<a>x)(?<a>y)", "(?<a>x)(?J:(?<a>y))",
                             "(?|(?<a>x)|(?<a>y))", "(?n)(?|()(?<a>x)|(?<a>y))",
                             "(*UTF)(*UTF8)\\x{CAFE}", "\\x0[\\o{7}]"}) {
    validate(source, {}, {});
  }
  validate("(?<a>x)(?<a>y)", "pcre.duplicate-name", {});
  validate("(*NO_JIT)(?<a>x)(?<a>y)", "pcre.duplicate-name", {});
  validate("(?J:(?<a>x))(?<a>y)", "pcre.duplicate-name", {});
  validate("(?J)(?<a>x)(?-J)(?<a>y)", "pcre.duplicate-name", {});
  validate("(?J)(?|(?<a>x)|(?<b>y))", "pcre.capture-number", "b");
  validate("a(*UTF)", "pcre.start-option", "UTF");
  validate("(*UTF8)(*UTF16)", "pcre.start-option", "UTF16");
  validate("a{4,2}", "pcre.repeat-order", "2");
  validate("a{65536}", "pcre.repeat-limit", "65536");
  validate("(?C256)a", "pcre.callout-number", "256");
  validate("[z-a]", "pcre.class-range", "a");
  validate("[[:bogus:]]", "pcre.posix-name", "bogus");
  validate("\\x", "pcre.escape", "\\x");
  validate("\\xg", "pcre.escape", "\\x");
  validate("[\\x]", "pcre.escape", "\\x");
  validate("\\o", "pcre.escape", "\\o");
  validate("[\\o7]", "pcre.escape", "\\o");
  validate("\\q", "pcre.escape", "\\q");
  validate("\\o{8}", "pcre.escape", "\\o{8}");
  validate("\\N{U+41}", "pcre.escape", "\\N{U+41}");
  validate("(*UTF)\\x{d800}", "pcre.escape", "\\x{d800}");
  validate("(*UTF)\\x{110000}", "pcre.escape", "\\x{110000}");
  validate("(?<=a+)b", "pcre.lookbehind-width", "a+");
  validate("(?<!a|(?:b{2,}))c", "pcre.lookbehind-width", "a|");
  validate("(?<1bad>a)", "pcre.group-name", "1bad");
  validate("(*UTF)(?<١>a)", "pcre.group-name", "١");
  validate("[\\R]", "pcre.class-escape", "\\R");
  validate("a(?i)+", "pcre.repeat-target", "(?i)");
}
}  // namespace pcre_audit
