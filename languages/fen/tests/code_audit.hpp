#pragma once

#include <functional>
#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "fen/CoreServices.hpp"
#include "fen/CounterValue.hpp"

namespace code_audit {
namespace ast = fen::ast;
inline void run() {
  auto language =
      cursiv::createLanguage<fen::FenCoreServices, fen::FenSharedCoreServices,
                             fen::install_core_module>();

  auto parse = [&](std::string_view source) {
    auto r = cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(r.valueAs<ast::Fen>() != nullptr);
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
  constexpr std::string_view board =
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
  for (const char* suffix : {"", " b", " b KQkq", " b KQkq a1", " b KQkq a1 45",
                             " b KQkq a1 45 12"}) {
    const std::string source = std::string(board) + suffix;
    const auto r = parse(source);
    const auto* n = r.valueAs<ast::Fen>();
    CHECK(n && n->placement && n->placement->ranks.size() == 8);
    if (n) {
      CHECK(n->color == (suffix[0] ? "b" : "w"));
      CHECK(n->castling == (source.find("KQkq") != source.npos ? "KQkq" : "-"));
      CHECK(n->enpassant == (source.find("a1") != source.npos ? "a1" : "-"));
      CHECK(n->halfmoveClock ==
                (source.find("45") != source.npos ? "45" : "0") &&
            n->fullmoveClock == (source.ends_with("12") ? "12" : "1"));
    }
  }
  {
    const std::string source =
        "\u2003" + std::string(board) + "\u00a0w\x1cHAha\u0085-\t0\n1\u2029";
    const auto r = parse(source);
    const auto* n = r.valueAs<ast::Fen>();
    CHECK(n && n->color == "w" && n->castling == "HAha" &&
          n->halfmoveClock == "0" && n->fullmoveClock == "1");
  }
  {
    const auto r = parse("4k3/8/8/8/8/8/8/R~3K2R w QKqk - 0 0");
    const auto* n = r.valueAs<ast::Fen>();
    if (n && n->placement && n->placement->ranks.size() == 8) {
      const auto& squares = n->placement->ranks[7]->squares;
      const auto* piece = squares.empty()
                              ? nullptr
                              : std::get_if<ast::PieceSquare*>(&squares[0]);
      CHECK(piece && *piece && (*piece)->piece == "R" &&
            (*piece)->promotion == "~");
      CHECK(n->castling == "QKqk" && n->fullmoveClock == "0");
    } else
      CHECK(!"promoted board");
  }
  {
    const std::string half(100, '9'), full(120, '8');
    const std::string source =
        std::string(board) + " w - - " + half + " " + full;
    const auto r = parse(source);
    const auto* n = r.valueAs<ast::Fen>();
    CHECK(n && n->halfmoveClock == half && n->fullmoveClock == full &&
          fen::counter_value(n->halfmoveClock) == half &&
          fen::counter_value(n->fullmoveClock) == full);
    CHECK(fen::counter_value("+1_000") == "1000" &&
          fen::counter_value("-0") == "0" && fen::counter_value("١٢") == "12" &&
          fen::counter_value("９９") == "99" && !fen::counter_value("-1") &&
          !fen::counter_value("1__0") && !fen::counter_value("1_") &&
          !fen::counter_value("1.5") &&
          !fen::counter_value("\xf8\x9d\x9f\x8e"));
    CHECK(fen::counter_value("+𝟎_𝟡_٧") == "97");
    CHECK(!fen::counter_value("\xc0\xb0") && !fen::counter_value("1\xe0") &&
          !fen::counter_value("\xed\xa0\x80") && !fen::counter_value("0²"));
  }
  {
    const auto r = parse("8/8/8/8/8/8/8/r\t6K w - - 0 1");
    const auto* n = r.valueAs<ast::Fen>();
    CHECK(n && n->placement && n->placement->ranks.size() == 8 &&
          n->placement->ranks[7]->squares.size() == 1 && n->color == "6K");
  }
  {
    const std::string source = "99/P~~X x KK z9 -1 abc extra";
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:fen", "fen", 0, source));
    doc.parseResult = parse(source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, source);
    for (const auto* n : doc.parseResult.nodes()) {
      if (const auto* p = cursiv::ast_cast<ast::Fen>(n)) {
        language.language.validator->checkFen(*p, accept);
        language.language.validator->checkCastling(*p, accept);
      }
      if (const auto* p = cursiv::ast_cast<ast::Placement>(n))
        language.language.validator->checkPlacement(*p, accept);
      if (const auto* p = cursiv::ast_cast<ast::Rank>(n))
        language.language.validator->checkRank(*p, accept);
      if (const auto* p = cursiv::ast_cast<ast::PieceSquare>(n))
        language.language.validator->checkPiece(*p, accept);
    }
    CHECK(errors == 11);
  }
}
}  // namespace code_audit
