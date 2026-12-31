#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pgn/CoreServices.hpp"
#include "pgn/Values.hpp"

namespace code_audit {
namespace ast = pgn::ast;
inline void run() {
  auto language =
      cursiv::createLanguage<pgn::PgnCoreServices, pgn::PgnSharedCoreServices,
                             pgn::install_core_module>();

  auto parse = [&](std::string_view source) {
    auto r = cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(r.valueAs<ast::Database>() != nullptr);
    std::unordered_set<const cursiv::AstNode*> reached;
    std::function<void(const cursiv::AstNode*, const cursiv::AstNode*)> visit =
        [&](const auto* n, const auto* parent) {
          if (!n) return;
          CHECK(n->parent == parent);
          if (!reached.insert(n).second) {
            CHECK(!"AST ownership");
            return;
          }
          language.language.astReflection->visitProperties(
              *n, [&](auto, auto, auto& child) { visit(&child, n); });
        };
    visit(r.value, nullptr);
    CHECK(reached.size() == r.nodes().size());
    return r;
  };
  {
    const auto r = parse("");
    const auto* db = r.valueAs<ast::Database>();
    CHECK(db && db->games.empty());
  }
  {
    const auto r = parse("1 . . . e4 *");
    const auto* db = r.valueAs<ast::Database>();
    const auto* m =
        db && db->games.size() == 1 && !db->games[0]->elements.empty()
            ? cursiv::ast_cast<ast::MoveNumber>(db->games[0]->elements[0])
            : nullptr;
    CHECK(m && m->number == "1" && std::ranges::count(m->dots, '.') == 3);
    const auto bare = parse("... e4 *");
    const auto* bd = bare.valueAs<ast::Database>();
    const auto* bm =
        bd && bd->games.size() == 1 && !bd->games[0]->elements.empty()
            ? cursiv::ast_cast<ast::MoveNumber>(bd->games[0]->elements[0])
            : nullptr;
    CHECK(bm && bm->number.empty() && bm->dots == "...");
  }
  for (const char* source :
       {"1.e4 e5", "[Event \"Header only\"]", "{ Comment only }"}) {
    const auto r = parse(source);
    const auto* db = r.valueAs<ast::Database>();
    CHECK(db && db->games.size() == 1 && !db->games[0]->terminated);
  }
  {
    const auto r = parse("1.e4 e5\n\n1.d4 d5\n");
    const auto* db = r.valueAs<ast::Database>();
    CHECK(db && db->games.size() == 2 && !db->games[0]->terminated &&
          !db->games[1]->terminated);
    const auto header = parse("[Event \"One\"]\n\n\n[Event \"Two\"]\n");
    const auto* hd = header.valueAs<ast::Database>();
    CHECK(hd && hd->games.size() == 2 && hd->games[0]->tags.size() == 1 &&
          hd->games[1]->tags.size() == 1 &&
          hd->games[0]->tags[0]->value == "One" &&
          hd->games[1]->tags[0]->value == "Two");
    for (const std::string end : {"\r", "\n", "\r\n"}) {
      const auto source = "[Event \"One\"]" + end + "[Result \"*\"]" + end +
                          end + "1. e4 e5 *" + end;
      const auto game = parse(source);
      const auto* db = game.valueAs<ast::Database>();
      CHECK(db && db->games.size() == 1 && db->games[0]->tags.size() == 2 &&
            db->games[0]->elements.size() == 3 && db->games[0]->terminated);
    }
  }
  {
    const auto r = parse("1.-- -- 2.Z0 Z0 3.0000 0000 4.@@@@ @@@@ *");
    std::vector<std::string_view> moves;
    for (const auto* n : r.nodes())
      if (const auto* m = cursiv::ast_cast<ast::SanMove>(n))
        moves.push_back(m->san);
    CHECK(moves == std::vector<std::string_view>{"--", "--", "Z0", "Z0", "0000",
                                                 "0000", "@@@@", "@@@@"});
  }
  {
    const std::string huge(100, '9');
    const std::string source =
        "1.e4! e5? 2.Nf3!! Nc6?? 3.Bb5!? a6?! $0005 $" + huge + " *";
    const auto r = parse(source);
    std::vector<std::string_view> nags;
    for (const auto* n : r.nodes())
      if (const auto* m = cursiv::ast_cast<ast::Nag>(n))
        nags.push_back(m->number);
    CHECK(nags.size() == 8);
    if (nags.size() == 8) {
      CHECK(nags[0] == "1" && nags[1] == "2" && nags[2] == "3" &&
            nags[3] == "4" && nags[4] == "5" && nags[5] == "6" &&
            nags[6] == "0005" && nags[7] == huge);
    }
    const std::string number(100, '8');
    const std::string numbered = number + ".e4 *";
    const auto big = parse(numbered);
    const auto* db = big.valueAs<ast::Database>();
    const auto* m =
        db && db->games.size() == 1 && !db->games[0]->elements.empty()
            ? cursiv::ast_cast<ast::MoveNumber>(db->games[0]->elements[0])
            : nullptr;
    CHECK(m && m->number == number && m->dots == ".");
  }
  {
    const auto r = parse(R"pgn([Event ""]
[Annotator "A \"Q\" \\ path \q"]

1.e4 *)pgn");
    const auto* db = r.valueAs<ast::Database>();
    if (db && db->games.size() == 1) {
      const auto* g = db->games[0];
      CHECK(g->tags.size() == 2 && g->tags[0]->value.empty() &&
            g->tags[1]->value == R"pgn(A \"Q\" \\ path \q)pgn");
      CHECK(g->terminated && g->result == ast::Result::unknown);
    } else
      CHECK(!"tagged game");
  }
  {
    const auto r = parse("[Event \"One\"]\n[Event \"Two\"]\n\n*");
    const auto* db = r.valueAs<ast::Database>();
    CHECK(db && db->games.size() == 1 && db->games[0]->tags.size() == 2 &&
          db->games[0]->tags[0]->value == "One" &&
          db->games[0]->tags[1]->value == "Two");
  }
  {
    const auto r = parse(
        "{ start }1.e4 {main} ({alternative}1.d4 d5 (1...Nf6 {Indian})) e5 "
        "2.Nf3 {line\n\ninside} *");
    unsigned comments = 0, variations = 0;
    bool start = false, multiline = false;
    for (const auto* n : r.nodes()) {
      if (const auto* c = cursiv::ast_cast<ast::Comment>(n)) {
        ++comments;
        start |= pgn::comment_value(c->raw) == "start";
        multiline |= pgn::comment_value(c->raw) == "line\n\ninside";
      }
      if (const auto* v = cursiv::ast_cast<ast::Variation>(n)) {
        ++variations;
        CHECK(v->closed);
      }
    }
    CHECK(comments == 5 && variations == 2 && start && multiline);
    CHECK(pgn::comment_value("{  double  }") == " double " &&
          pgn::comment_value("{ tail ") == "tail ");
  }
  {
    const std::string source =
        "[Result \"1-0\"]\n\n1.e4 (1.d4))) 0-1\n\n((1.c4 *\n\n{ open comment ";
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:pgn", "pgn", 0, source));
    doc.parseResult = parse(source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, source);
    for (const auto* n : doc.parseResult.nodes()) {
      if (const auto* p = cursiv::ast_cast<ast::Game>(n))
        language.language.validator->checkGame(*p, accept);
      if (const auto* p = cursiv::ast_cast<ast::Variation>(n))
        language.language.validator->checkVariation(*p, accept);
      if (const auto* p = cursiv::ast_cast<ast::Comment>(n))
        language.language.validator->checkComment(*p, accept);
      if (const auto* p = cursiv::ast_cast<ast::UnexpectedClose>(n))
        language.language.validator->checkUnexpectedClose(*p, accept);
    }
    CHECK(errors == 6);
  }
  // PGN1994 requires equality even when exactly one marker is '*'. The
  // forgiving python-chess reader does not itself diagnose all conflicts.
  for (const char* source :
       {"[Result \"1-0\"]\n\n1.e4 *", "[Result \"*\"]\n\n1.e4 1-0"}) {
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:result", "pgn", 0, source));
    doc.parseResult = parse(source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, source);
    for (const auto* node : doc.parseResult.nodes())
      if (const auto* game = cursiv::ast_cast<ast::Game>(node))
        language.language.validator->checkGame(*game, accept);
    CHECK(errors == 1);
  }
  {
    const auto r = parse("% initial\n\n% escaped\n1.e4\n% ignored e5\ne5 *");
    unsigned moves = 0;
    for (const auto* node : r.nodes())
      moves += cursiv::ast_cast<ast::SanMove>(node) != nullptr;
    CHECK(moves == 2);
    parse("\xEF\xBB\xBF% first\r% second\r\n1.e4 *");
    for (const char* source : {"1.e4 % garbage e5 *", " % hidden\n1.e4 *",
                               "\n\t% hidden\ne4 *", "[Event \"a\\\nb\"] *",
                               "[Event \"a\\\rb\"] *"}) {
      const auto bad = language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
    }
  }
}
}  // namespace code_audit
