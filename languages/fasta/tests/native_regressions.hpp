#pragma once

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "fasta/ast.hpp"

inline void native_regressions(const auto& services) {
  namespace ast = fasta::ast;

  const auto parsed = cursiv::test::expectCleanParse(
      *services.parser,
      "metadata\r\n;preamble\r\n>α  \t\r\n\r\nAC "
      "-.*?12\r\n;retained\r\nTG\r\n>second\rCC");

  const auto* document = cursiv::ast_cast<ast::Document>(parsed.value);
  CHECK(document && document->preamble.size() == 2 &&
        document->records.size() == 2);
  if (document && document->preamble.size() == 2 &&
      document->records.size() == 2) {
    const auto* first = document->records[0];
    const auto* second = document->records[1];
    CHECK(first && first->description && first->description->text == "α  \t" &&
          first->body.size() == 4);
    if (first && first->description && first->body.size() == 4) {
      CHECK(cursiv::ast_cast<ast::BlankLine>(first->body[0]) != nullptr);
      const auto* sequence =
          cursiv::ast_cast<ast::SequenceLine>(first->body[1]);
      const auto* comment = cursiv::ast_cast<ast::CommentLine>(first->body[2]);
      CHECK(sequence && sequence->text == "AC -.*?12" && comment &&
            comment->text == "retained");
    }
    const auto* last =
        second && second->body.size() == 1
            ? cursiv::ast_cast<ast::SequenceLine>(second->body[0])
            : nullptr;
    CHECK(second && second->description &&
          second->description->text == "second" && last && last->text == "CC");
    CHECK(parsed.nodes().size() == 12);
    for (const auto* line : document->preamble) CHECK(line->parent == document);
    for (const auto* record : document->records) {
      CHECK(record->parent == document &&
            record->description->parent == record);
      for (const auto* line : record->body) CHECK(line->parent == record);
    }
  }
  {
    const auto source = cursiv::test::expectCleanParse(
        *services.parser, ">id|free text\n ;literal\n A>C;D\n");
    const auto* d = source.template valueAs<ast::Document>();
    const auto* r = d && d->records.size() == 1 ? d->records[0] : nullptr;
    const auto* first = r && r->body.size() == 2
                            ? cursiv::ast_cast<ast::SequenceLine>(r->body[0])
                            : nullptr;
    const auto* second = r && r->body.size() == 2
                             ? cursiv::ast_cast<ast::SequenceLine>(r->body[1])
                             : nullptr;
    CHECK(r && r->description->text == "id|free text" && first &&
          first->text == " ;literal" && second && second->text == " A>C;D");
  }
  for (std::string text :
       {"", "metadata\n;comment\n", ">\n>second", ">id\nACD-EF.*?123xyz\n",
        ">id\nA\tC G\t\n", ">séquence\n;commenté\nACGT\n",
        "métadonnées\n>id\nACT\n"}) {
    const auto result = cursiv::test::validationHelper(services, text);
    CHECK(result.diagnostics.empty());
  }
  for (std::string text : {">id\nACéGT\n", ">id\nACαGT\n", ">id\nAC🙂GT\n"}) {
    cursiv::test::expectCleanParse(*services.parser, text, text);

    const auto result = cursiv::test::validationHelper(services, text);
    CHECK(result.diagnostics.size() == 1 &&
          result.diagnostics[0].message == "Sequence data must be ASCII." &&
          result.diagnostics[0].range.begin == 4 &&
          result.diagnostics[0].range.end == text.size() - 1);
  }
}
