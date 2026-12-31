// The grammar's smoke test: every document under example/ that is not
// expected to fail parses clean, and a few real field values read back
// correctly -- a converter that silently gave the wrong value would still
// pass a structural-only check.

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "arden/CoreServices.hpp"
#include "arden/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<arden::ArdenCoreServices,
                                               arden::ArdenSharedCoreServices,
                                               arden::install_core_module>();

  // Arden2ByteCode's native ParseHelpers defines doubled quotes and the
  // folding of physical lines inside a string. Inspect the actual value.
  {
    const std::string basis = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/self_reference.mlm");
    const std::string original = "action: write this_mlm;";
    const auto pos = basis.find(original);
    REQUIRE(pos != std::string::npos);
    const struct {
      std::string_view literal;
      std::string_view value;
    } cases[] = {{"\"quoted\"\" text\"", "quoted\" text"},
                 {"\"one \n  two\"", "one two"},
                 {"\"one\n\n  two\"", "one\ntwo"},
                 {"\"one\r\n  two\"", "one two"}};
    for (const auto& c : cases) {
      std::string text = basis;
      text.replace(pos, original.size(),
                   "action: write " + std::string(c.literal) + ";");
      const auto version = text.find("version 3;;");
      text.replace(version, std::string_view("version 3;;").size(),
                   "version \t 3;;");
      const auto r =
          cursiv::test::expectCleanParse(*language.language.parser, text);

      bool found = false;
      for (const auto* node : r.nodes())
        if (const auto* string = as<arden::ast::StringLit>(node))
          found |= string->value == c.value;
      CHECK(found);
    }
  }

  std::vector<std::filesystem::path> paths;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file()) paths.push_back(entry.path());
  REQUIRE(!paths.empty());

  // Every document's text stays alive for the whole run: every string_view
  // in a tree points into it.
  std::vector<std::string> texts;
  texts.reserve(paths.size());
  std::vector<cursiv::ParseResult> results;
  results.reserve(paths.size());

  for (const auto& path : paths) {
    texts.push_back(cursiv::test::readFile(path.string()));
    cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, texts.back());

    REQUIRE(result.value->type == &cursiv::kAstTypeTag<arden::ast::Mlm>);
    results.push_back(std::move(result));
  }

  // "Contraindication Alert.mlm": read real field values back out, so a
  // converter that silently mis-decoded one would still fail here.
  const arden::ast::Mlm* alert = nullptr;
  for (std::size_t i = 0; i < paths.size(); ++i)
    if (paths[i].filename() == "Contraindication Alert.mlm")
      alert = static_cast<const arden::ast::Mlm*>(results[i].value);
  REQUIRE(alert != nullptr);

  REQUIRE(alert->maintenance != nullptr);
  CHECK(alert->maintenance->title == "Check for penicillin allergy");
  CHECK(alert->maintenance->mlmName == "pen_allergy");
  CHECK(alert->maintenance->validation == "testing");
  CHECK(alert->maintenance->date == "1991-03-18");

  REQUIRE(alert->library != nullptr);
  CHECK(alert->library->keywords == "penicillin; allergy");

  REQUIRE(alert->knowledge != nullptr);
  CHECK(alert->knowledge->type == "data-driven");
  REQUIRE(alert->knowledge->dataStatements.size() == 2);
  // `penicillin_order := event {medication_order where class = penicillin};`
  const auto* first_assign =
      as<arden::ast::IdentReadAssignStmt>(alert->knowledge->dataStatements[0]);
  REQUIRE(first_assign != nullptr);
  CHECK(first_assign->target == "penicillin_order");
  const auto* mapping = as<arden::ast::MappingExpr>(first_assign->value);
  REQUIRE(mapping != nullptr);
  CHECK(mapping->kind == "event");

  REQUIRE(alert->knowledge->urgency != nullptr);
  const auto* urgency_number =
      as<arden::ast::NumberLit>(alert->knowledge->urgency);
  REQUIRE(urgency_number != nullptr);
  CHECK(urgency_number->value == 50.0);

  REQUIRE(alert->resources != nullptr);
  CHECK(alert->resources->defaultLanguage == "en");
  REQUIRE(alert->resources->languages.size() == 1);
  CHECK(alert->resources->languages[0]->code == "en");

  // self_reference.mlm: this port's own corpus, exercising the mlm-self
  // reference -- no upstream example uses it.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/self_reference.mlm");
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* mlm = as<arden::ast::Mlm>(result.value);
    REQUIRE(mlm != nullptr);
    REQUIRE(mlm->knowledge != nullptr);
    REQUIRE(mlm->knowledge->dataStatements.size() == 2);
    const auto* self_stmt =
        as<arden::ast::IdentReadAssignStmt>(mlm->knowledge->dataStatements[0]);
    const auto* self_ref = self_stmt != nullptr
                               ? as<arden::ast::MlmRefExpr>(self_stmt->value)
                               : nullptr;
    REQUIRE(self_ref != nullptr);
    REQUIRE(self_ref->self);
    const auto* other_stmt =
        as<arden::ast::IdentReadAssignStmt>(mlm->knowledge->dataStatements[1]);
    const auto* other_ref = other_stmt != nullptr
                                ? as<arden::ast::MlmRefExpr>(other_stmt->value)
                                : nullptr;
    REQUIRE(other_ref != nullptr);
    REQUIRE(!other_ref->self);
    CHECK(other_ref->name == "other_mlm_name");
    CHECK(other_ref->institution == "Test Hospital");
  }

  // Annex A4 precedence probes: a minimal MLM shell around one data-slot
  // expression, read back at the AST level to discriminate the ladder this
  // port now builds from the one it built before the A4 rebuild.
  {
    const char* const shell =
        "maintenance:\n"
        "title: t;;\n"
        "mlmname: m;;\n"
        "arden: version 3;;\n"
        "version: v;;\n"
        "institution: i;;\n"
        "author: a;;\n"
        "specialist: s;;\n"
        "date: 2020-01-01;;\n"
        "validation: testing;;\n"
        "library:\n"
        "purpose: p;;\n"
        "explanation: e;;\n"
        "keywords: k;;\n"
        "knowledge:\n"
        "type: data-driven;;\n"
        "data:\n"
        "var := ";
    const char* const tail =
        ";\n"
        ";;\n"
        "evoke: ;;\n"
        "logic: ;;\n"
        "action: ;;\n"
        "resources:\n"
        "default: en;;\n"
        "language: en;;\n"
        "end:\n";

    // Every probed text stays alive for the whole run: `value` and every
    // node under it point into it.
    std::vector<std::string> probe_texts;
    std::vector<cursiv::ParseResult> probe_results;
    probe_texts.reserve(64);
    probe_results.reserve(64);

    auto probe = [&](const std::string& expr) -> const arden::ast::Expr* {
      probe_texts.push_back(shell + expr + tail);
      probe_results.push_back(language.language.parser->parse(
          probe_texts.back(), cursiv::kNoCancel));
      const cursiv::ParseResult& result = probe_results.back();
      if (result.cst().recovered() || !result.diagnostics.empty())
        return nullptr;
      const auto* mlm = as<arden::ast::Mlm>(result.value);
      if (mlm == nullptr || mlm->knowledge == nullptr ||
          mlm->knowledge->dataStatements.empty())
        return nullptr;
      const auto* assign =
          as<arden::ast::AssignStmt>(mlm->knowledge->dataStatements[0]);
      if (assign == nullptr) return nullptr;
      // A bare `expr` is a one-item ExprList (ast.hpp): unwrap it. A
      // trailing `[...]`/`.` instead nests an IndexExpr/FieldExpr directly
      // over the comma list, so `value` is already the probed node.
      const auto* list = as<arden::ast::ExprList>(assign->value);
      if (list != nullptr)
        return list->items.size() == 1 ? list->items[0] : nullptr;
      return assign->value;
    };
    // A `[...]` step's own base is built through ExprCommaList too, so it
    // carries the same one-item-ExprList wrapping as `probe()` unwraps.
    auto unwrap = [](const arden::ast::Expr* e) -> const arden::ast::Expr* {
      const auto* list = as<arden::ast::ExprList>(e);
      return list != nullptr && list->items.size() == 1 ? list->items[0] : e;
    };

    for (const auto& [expr, expected] :
         {std::pair{"time of x", "time"},
          std::pair{"time of day of x", "time of day"},
          std::pair{"increase of x", "increase"},
          std::pair{"decrease of x", "decrease"},
          std::pair{"percent increase of x", "percent increase"},
          std::pair{"% decrease of x", "percent decrease"}}) {
      const auto* op = as<arden::ast::FuncApply>(probe(expr));
      CHECK(op && op->func == expected &&
            as<arden::ast::IdentExpr>(op->operand));
    }
    for (const auto expr : {"0000-00-00", "2000-02-29", "23:59",
                            "13:45:59.124Z", "2000-02-29T23:59:59.999-05:30"})
      CHECK(as<arden::ast::TimeLit>(probe(expr)));
    for (const auto expr :
         {"1900-02-29", "23:60", "12:45:75", "2000-02-29T23:59:59.999-05:60"}) {
      const std::string source = shell + std::string(expr) + tail;
      const auto parsed =
          language.language.parser->parse(source, cursiv::kNoCancel);
      REQUIRE(parsed.diagnostics.size() == 1);
      const auto& range = parsed.diagnostics.front();
      CHECK(source.substr(range.begin, range.end - range.begin) == expr);
    }

    // seqto and AS bind tightest of all -- beside the named functions and
    // `.`, nowhere near NOT/AND/OR.
    const auto* seqto_add = as<arden::ast::BinaryExpr>(probe("a seqto b + c"));
    REQUIRE(seqto_add != nullptr);
    CHECK(seqto_add->op == arden::ast::BinOp::add);
    REQUIRE(as<arden::ast::FuncApply>(seqto_add->left) != nullptr);

    const auto* seqto_as =
        as<arden::ast::FuncApply>(probe("a seqto b as number"));
    REQUIRE(seqto_as != nullptr);
    REQUIRE(as<arden::ast::CastExpr>(seqto_as->from) != nullptr);

    // Unary +/- reads looser than binary +/-, matching HL7's own errata
    // ("... has higher precedence than unary minus"): `-a+b` is `-(a+b)`.
    const auto* neg = as<arden::ast::FuncApply>(probe("-a + b"));
    REQUIRE(neg != nullptr);
    CHECK(neg->func == "-");
    REQUIRE(as<arden::ast::BinaryExpr>(neg->operand) != nullptr);

    // `[...]` (loosest of the postfix pair) applies to the whole sum, not
    // just its right addend: `a+b[1]` is `(a+b)[1]`.
    const auto* idx = as<arden::ast::IndexExpr>(probe("a + b[1]"));
    REQUIRE(idx != nullptr);
    REQUIRE(as<arden::ast::BinaryExpr>(unwrap(idx->base)) != nullptr);

    // `.` (tightest besides seqto/as) binds before `+`: `a+b.c` is
    // `a+(b.c)`, not `(a+b).c`.
    const auto* dot_add = as<arden::ast::BinaryExpr>(probe("a + b.c"));
    REQUIRE(dot_add != nullptr);
    REQUIRE(as<arden::ast::FieldExpr>(dot_add->right) != nullptr);

    // A `[...]` step still admits a trailing `.field` (the corpus's own
    // `namelist[1].FirstName`, `my_obj.message_list[n].msg`): `.` here is
    // the loose group's own continuation, not a second route into the
    // tight one.
    const auto* chained = as<arden::ast::FieldExpr>(probe("x[1].y"));
    REQUIRE(chained != nullptr);
    REQUIRE(as<arden::ast::IndexExpr>(chained->base) != nullptr);

    // `matches pattern` moved out of the flat comparison group to the tight
    // cluster near duration suffixes: it now binds tighter than `=`.
    const auto* cmp_matches = as<arden::ast::BinaryComparison>(
        probe("\"x\" matches pattern \"y\" = true"));
    REQUIRE(cmp_matches != nullptr);
    REQUIRE(as<arden::ast::MatchesPattern>(cmp_matches->left) != nullptr);

    // Factoring the matches head must retain the existing precedence and
    // wider right operand, without the indirect ExprStringPrefix cycle.
    const auto* add_matches =
        as<arden::ast::BinaryExpr>(probe("1 + 2 matches pattern \"x\""));
    REQUIRE(add_matches != nullptr);
    CHECK(add_matches->op == arden::ast::BinOp::add);
    REQUIRE(as<arden::ast::NumberLit>(add_matches->left) != nullptr);
    REQUIRE(as<arden::ast::MatchesPattern>(add_matches->right) != nullptr);

    const auto* matches_add =
        as<arden::ast::MatchesPattern>(probe("a matches pattern b + c"));
    REQUIRE(matches_add != nullptr);
    REQUIRE(as<arden::ast::BinaryExpr>(matches_add->pattern) != nullptr);

    const auto* neg_matches =
        as<arden::ast::FuncApply>(probe("-a + b matches pattern c"));
    const auto* neg_matches_add =
        neg_matches != nullptr
            ? as<arden::ast::BinaryExpr>(neg_matches->operand)
            : nullptr;
    REQUIRE(neg_matches != nullptr);
    CHECK(neg_matches->func == "-");
    REQUIRE(neg_matches_add != nullptr);
    REQUIRE(as<arden::ast::MatchesPattern>(neg_matches_add->right) != nullptr);

    const auto* upper_matches = as<arden::ast::CaseConvExpr>(
        probe("uppercase \"x\" matches pattern \"y\""));
    REQUIRE(upper_matches != nullptr);
    REQUIRE(upper_matches->upper);
    REQUIRE(as<arden::ast::MatchesPattern>(upper_matches->value) != nullptr);

    const auto* trim_matches = as<arden::ast::TrimExpr>(
        probe("trim left \"x\" matches pattern \"y\""));
    REQUIRE(trim_matches != nullptr);
    CHECK(trim_matches->side == "left");
    REQUIRE(as<arden::ast::MatchesPattern>(trim_matches->value) != nullptr);

    const auto* concat_matches =
        as<arden::ast::BinaryExpr>(probe("a || b matches pattern c"));
    const auto* matches_concat =
        as<arden::ast::BinaryExpr>(probe("a matches pattern b || c"));
    REQUIRE(concat_matches != nullptr);
    CHECK(concat_matches->op == arden::ast::BinOp::concat);
    REQUIRE(as<arden::ast::MatchesPattern>(concat_matches->right) != nullptr);
    REQUIRE(matches_concat != nullptr);
    CHECK(matches_concat->op == arden::ast::BinOp::concat);
    REQUIRE(as<arden::ast::MatchesPattern>(matches_concat->left) != nullptr);

    const auto* matches_chain = as<arden::ast::MatchesPattern>(
        probe("a matches pattern b matches pattern c"));
    REQUIRE(matches_chain != nullptr);
    REQUIRE(as<arden::ast::IdentExpr>(matches_chain->value) != nullptr);
    REQUIRE(as<arden::ast::MatchesPattern>(matches_chain->pattern) != nullptr);

    const auto* localized_matches = as<arden::ast::MatchesPattern>(
        probe("localized 'x' matches pattern y"));
    const auto* localized_value =
        localized_matches != nullptr
            ? as<arden::ast::LocalizedExpr>(localized_matches->value)
            : nullptr;
    REQUIRE(localized_value != nullptr);
    CHECK(localized_value->term == "x");

    const auto* parenthesized_prefix = as<arden::ast::MatchesPattern>(
        probe("(uppercase \"x\") matches pattern \"Y\""));
    const auto* parenthesized_case =
        parenthesized_prefix != nullptr
            ? as<arden::ast::CaseConvExpr>(unwrap(parenthesized_prefix->value))
            : nullptr;
    REQUIRE(parenthesized_case != nullptr);
    REQUIRE(parenthesized_case->upper);
    REQUIRE(as<arden::ast::StringLit>(parenthesized_case->value) != nullptr);
    CHECK(parenthesized_prefix->value->parent == parenthesized_prefix);
    CHECK(parenthesized_case->parent == parenthesized_prefix->value);

    const auto* duration_ago = as<arden::ast::FuncApply>(probe("3 days ago"));
    const auto* days = duration_ago != nullptr
                           ? as<arden::ast::FuncApply>(duration_ago->operand)
                           : nullptr;
    REQUIRE(duration_ago != nullptr);
    CHECK(duration_ago->func == "ago");
    REQUIRE(days != nullptr);
    CHECK(days->func == "days");
    REQUIRE(as<arden::ast::NumberLit>(days->operand) != nullptr);
    CHECK(days->parent == duration_ago);
    CHECK(days->operand->parent == days);

    const auto* parenthesized_ago =
        as<arden::ast::FuncApply>(probe("(3 days) ago"));
    const auto* parenthesized_days =
        parenthesized_ago != nullptr
            ? as<arden::ast::FuncApply>(unwrap(parenthesized_ago->operand))
            : nullptr;
    REQUIRE(parenthesized_ago != nullptr);
    CHECK(parenthesized_ago->func == "ago");
    REQUIRE(parenthesized_days != nullptr);
    CHECK(parenthesized_days->func == "days");
    CHECK(parenthesized_ago->operand->parent == parenthesized_ago);
    CHECK(parenthesized_days->parent == parenthesized_ago->operand);

    const auto* ago_matches =
        as<arden::ast::MatchesPattern>(probe("3 days ago matches pattern x"));
    const auto* matched_ago =
        ago_matches != nullptr ? as<arden::ast::FuncApply>(ago_matches->value)
                               : nullptr;
    REQUIRE(matched_ago != nullptr);
    CHECK(matched_ago->func == "ago");

    const auto* pattern_match =
        as<arden::ast::MatchesPattern>(probe("x matches pattern y days ago"));
    const auto* pattern_ago =
        pattern_match != nullptr
            ? as<arden::ast::FuncApply>(pattern_match->pattern)
            : nullptr;
    const auto* pattern_days =
        pattern_ago != nullptr ? as<arden::ast::FuncApply>(pattern_ago->operand)
                               : nullptr;
    REQUIRE(pattern_ago != nullptr);
    CHECK(pattern_ago->func == "ago");
    REQUIRE(pattern_days != nullptr);
    CHECK(pattern_days->func == "days");

    // The port also accepts type-inconsistent combinations of Boolean
    // matches and duration-only ago. Give both backends one stable shape:
    // the wider pattern argument contains the next ago/matches pair.
    const auto* mixed_matches = as<arden::ast::MatchesPattern>(
        probe("a matches pattern b ago matches pattern y"));
    const auto* mixed_pattern =
        mixed_matches != nullptr
            ? as<arden::ast::MatchesPattern>(mixed_matches->pattern)
            : nullptr;
    const auto* mixed_ago =
        mixed_pattern != nullptr
            ? as<arden::ast::FuncApply>(mixed_pattern->value)
            : nullptr;
    REQUIRE(mixed_matches != nullptr);
    REQUIRE(as<arden::ast::IdentExpr>(mixed_matches->value) != nullptr);
    REQUIRE(mixed_ago != nullptr);
    CHECK(mixed_ago->func == "ago");
    CHECK(mixed_pattern->parent == mixed_matches);
    CHECK(mixed_ago->parent == mixed_pattern);

    REQUIRE(probe("3 days days") == nullptr);
    REQUIRE(probe("x ago ago") == nullptr);

    // `first n from l` is the function, as the standard's examples
    // (SyntaxTest.mlm) write `MINIMUM 2 FROM (11, 14, 13, 12)`; only
    // parentheses make `(first n)` the left side of a time comparison.
    const auto* first_from = as<arden::ast::FuncApply>(probe("first 2 from l"));
    REQUIRE(first_from != nullptr);
    CHECK(first_from->func == "first");
    REQUIRE(as<arden::ast::ExprList>(first_from->operand) != nullptr);
    REQUIRE(as<arden::ast::IdentExpr>(first_from->from) != nullptr);

    const auto* index_min =
        as<arden::ast::FuncApply>(probe("index minimum 2 from (11, 14)"));
    REQUIRE(index_min != nullptr);
    REQUIRE(index_min->index);
    REQUIRE(as<arden::ast::ExprList>(index_min->operand) != nullptr);
    REQUIRE(as<arden::ast::ExprList>(index_min->from) != nullptr);

    const auto* nested =
        as<arden::ast::FuncApply>(probe("last (first n from l)"));
    REQUIRE(nested != nullptr);
    CHECK(nested->func == "last");
    REQUIRE(as<arden::ast::ExprList>(nested->operand) != nullptr);

    const auto* using_from =
        as<arden::ast::FuncApply>(probe("first 2 from l using it"));
    REQUIRE(using_from != nullptr);
    REQUIRE(using_from->from != nullptr);
    REQUIRE(as<arden::ast::ItExpr>(using_from->extra) != nullptr);

    const auto* using_max =
        as<arden::ast::FuncApply>(probe("maximum l using it"));
    REQUIRE(using_max != nullptr);
    REQUIRE(as<arden::ast::IdentExpr>(using_max->operand) != nullptr);
    REQUIRE(as<arden::ast::ItExpr>(using_max->extra) != nullptr);

    const auto* paren_from =
        as<arden::ast::BinaryComparison>(probe("(first 2) from t"));
    REQUIRE(paren_from != nullptr);
    CHECK(paren_from->op == arden::ast::CompareOp::from_rel);
    REQUIRE(as<arden::ast::ExprList>(paren_from->left) != nullptr);

    const auto* duration_from =
        as<arden::ast::BinaryComparison>(probe("3 days from t"));
    REQUIRE(duration_from != nullptr);
    CHECK(duration_from->op == arden::ast::CompareOp::from_rel);

    // AT LEAST and AT MOST name their list with OF or FROM.
    REQUIRE(as<arden::ast::FuncApply>(probe("at least 2 from (a, b)")) !=
            nullptr);
    REQUIRE(as<arden::ast::FuncApply>(probe("at most 2 aretrue from (a, b)")) !=
            nullptr);
    REQUIRE(as<arden::ast::FuncApply>(probe("at least 2 of (a, b)")) !=
            nullptr);
    CHECK(probe("at least 2 (a, b)") == nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("arden_grammar_test");
}
