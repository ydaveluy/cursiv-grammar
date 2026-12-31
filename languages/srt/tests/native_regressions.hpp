#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "srt/ast.hpp"

inline void native_regressions(const auto& services) {
  namespace ast = srt::ast;

  const std::string source =
      "\xEF\xBB\xBFmetadata\r\n"
      "000000000000000000000000000000000001\r\n"
      "0:0:1.5\t-->\t0:0:2,67 X1:10 X2:20 Y1:30 Y2:40\r\n"
      "<i>café</i>\r\n\r\n\xEF\xBB\xBFtext\r\n2026\r\nlast\r\n"
      "0:0:3,0-->0:0:4,0\r\nsecond";
  const auto result = cursiv::test::expectCleanParse(*services.parser, source);

  const auto* doc = cursiv::ast_cast<ast::Document>(result.value);
  CHECK(doc && doc->preamble.size() == 1 && doc->preamble[0] == "metadata" &&
        doc->subtitles.size() == 2);
  if (doc && doc->subtitles.size() == 2) {
    const auto* first = doc->subtitles[0];
    const auto* second = doc->subtitles[1];
    CHECK(first->number &&
          *first->number == "000000000000000000000000000000000001");
    CHECK(first->start == "0:0:1.5" && first->end == "\t0:0:2,67" &&
          first->settings == " X1:10 X2:20 Y1:30 Y2:40");
    CHECK(first->lines.size() == 4 && first->lines[0] == "<i>café</i>" &&
          first->lines[1] == "\xEF\xBB\xBFtext" && first->lines[2] == "2026" &&
          first->lines[3] == "last");
    CHECK(!second->number && second->start == "0:0:3,0" &&
          second->end == "0:0:4,0" && second->lines.size() == 1 &&
          second->lines[0] == "second");
    CHECK(first->parent == doc && second->parent == doc &&
          result.nodes().size() == 3);
  }
  {
    const std::string limits =
        "1\n0:0:0,+0002147483647 --> 0:0:1,-2147483648\ntext\n";
    CHECK(cursiv::test::validationHelper(services, limits).diagnostics.empty());
    const std::string overflow =
        "1\n0:0:0,+0002147483648 --> 0:0:1,-2147483649\ntext\n";
    const auto validated = cursiv::test::validationHelper(services, overflow);
    CHECK(validated.diagnostics.size() == 2);
    if (validated.diagnostics.size() == 2) {
      const auto start = validated.diagnostics[0].range;
      const auto end = validated.diagnostics[1].range;
      CHECK(overflow.substr(start.begin, start.end - start.begin) ==
            "+0002147483648");
      CHECK(overflow.substr(end.begin, end.end - end.begin) == "-2147483649");
    }
  }
  for (std::string text :
       {"", "metadata\n", "1\n0:0:1,0-->0:0:2,0\nhello",
        "0:0:1,0 --> 0:0:2,0\nhello\n", "1\r0:0:1,0 --> 0:0:2,0\rhello\r",
        "9\n0:99:99,1234 --> 2:0:0,12345\nhello\n",
        "2 garbage\n0:0:1,0 --> 0:0:2,0\nhello\n",
        "-1\n-1:+2:-3,+4 --> +1:-2:+3,-4\nhello\n",
        "\xEF\xBB\xBF"
        "0:0:1,0 --> 0:0:2,0\nhello\n"}) {
    const auto validated = cursiv::test::validationHelper(services, text);
    CHECK(validated.diagnostics.empty());
  }
  const auto negative = cursiv::test::expectCleanParse(
      *services.parser,
      "1\n0:0:1,0 --> 0:0:2,0\ncaption\n-1\n0:0:3,0 --> 0:0:4,0\nnext\n");
  const auto* captions = cursiv::ast_cast<ast::Document>(negative.value);
  CHECK(captions && captions->subtitles.size() == 2 &&
        captions->subtitles[0]->lines.size() == 2 &&
        captions->subtitles[0]->lines[1] == "-1" &&
        !captions->subtitles[1]->number);
  for (const char* line : {"2 caption", "2 ", "-000caption"}) {
    const std::string text = std::string("0:0:1,0 --> 0:0:2,0\n") + line +
                             "\n0:0:3,0 --> 0:0:4,0\nnext\n";
    const auto parsed =
        cursiv::test::expectCleanParse(*services.parser, text, text);
    const auto* d = cursiv::ast_cast<ast::Document>(parsed.value);
    CHECK(d && d->subtitles.size() == 2 && d->subtitles[0]->lines.size() == 1 &&
          d->subtitles[0]->lines[0] == line && !d->subtitles[1]->number);
  }
  const auto double_bom = cursiv::test::expectCleanParse(
      *services.parser,
      "\xEF\xBB\xBF\xEF\xBB\xBFmetadata\n1\n0:0:1,0 --> 0:0:2,0\nhello\n");
  const auto* boms = cursiv::ast_cast<ast::Document>(double_bom.value);
  CHECK(boms && boms->preamble.size() == 1 &&
        boms->preamble[0] == "\xEF\xBB\xBFmetadata" &&
        boms->subtitles.size() == 1);
  for (std::string text : {"1\n0:0:0,2147483648 --> 0:0:1,0\ntext\n",
                           "1\n0:-2147483649:0,0 --> 0:0:1,0\ntext\n"}) {
    cursiv::test::expectCleanParse(*services.parser, text, text);

    const auto validated = cursiv::test::validationHelper(services, text);
    CHECK(validated.diagnostics.size() == 1 &&
          validated.diagnostics[0].message ==
              "A timestamp component must fit a signed 32-bit integer." &&
          validated.diagnostics[0].range.begin <
              validated.diagnostics[0].range.end);
  }
}
