#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "wktcrsv1/CoreServices.hpp"
#include "wktcrsv1/ast.hpp"

namespace native_regressions {
inline void run() {
  auto language = cursiv::createLanguage<wktcrsv1::WktCrsV1CoreServices,
                                         wktcrsv1::WktCrsV1SharedCoreServices,
                                         wktcrsv1::install_core_module>();

  namespace ast = wktcrsv1::ast;
  const std::string source =
      "local_cs[\"L\",LOCAL_DATUM[\"D\",999999999999999999999999999999],UNIT["
      "\"m\",.5],AXIS[\"X\",EAST]]";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  auto* document = cursiv::ast_cast<ast::PropsFile>(result.value);

  auto* definition = document && document->rows.size() == 1
                         ? cursiv::ast_cast<ast::Definition>(document->rows[0])
                         : nullptr;
  CHECK(definition && definition->wkt &&
        definition->wkt->keyword == "local_cs");
  if (definition && definition->wkt && definition->wkt->arguments.size() == 4) {
    auto* datum = cursiv::ast_cast<ast::Clause>(definition->wkt->arguments[1]);
    auto* number = datum && datum->arguments.size() == 2
                       ? cursiv::ast_cast<ast::Number>(datum->arguments[1])
                       : nullptr;
    CHECK(number && number->literal == "999999999999999999999999999999");
  } else
    CHECK(!"ordered arguments retained");
  const std::string properties =
      "CUSTOM:WGS.84=LOCAL_CS[\"first\"]\n0004326=LOCAL_CS[\"second\"]\n";
  const auto mapped =
      cursiv::test::expectCleanParse(*language.language.parser, properties);
  auto* rows = cursiv::ast_cast<ast::PropsFile>(mapped.value);
  CHECK(rows && rows->rows.size() == 2);
  if (rows && rows->rows.size() == 2) {
    auto* first = cursiv::ast_cast<ast::EpsgDefLine>(rows->rows[0]);
    auto* second = cursiv::ast_cast<ast::EpsgDefLine>(rows->rows[1]);
    CHECK(first && second && first->code == "CUSTOM:WGS.84" &&
          second->code == "0004326");
  }
  const std::string esri =
      "GEOGCS[\"G\",DATUM[\"D\",SPHEROID[\"S\",6378137,298.257223563]],PRIMEM["
      "\"G\",0],UNIT[\"degree\",1]],VERTCS[\"H\",VDATUM[\"V\"],UNIT[\"m\",1]]";
  const auto esriParsed =
      cursiv::test::expectCleanParse(*language.language.parser, esri);
  auto* esriRoot = cursiv::ast_cast<ast::PropsFile>(esriParsed.value);
  auto* esriDefinition =
      esriRoot && esriRoot->rows.size() == 1
          ? cursiv::ast_cast<ast::Definition>(esriRoot->rows[0])
          : nullptr;
  CHECK(esriDefinition && esriDefinition->vertical &&
        esriDefinition->vertical->keyword == "VERTCS");
  for (const char* text :
       {"LOCAL_CS[\"L\"]",
        "VERT_CS[\"height\",VERT_DATUM[\"D\",2005],UNIT[\"m\",1]]",
        "GEOCCS[\"G\",DATUM[\"D\",SPHEROID[\"S\",6378137,298.257223563]],"
        "PRIMEM[\"G\",0],UNIT[\"m\",1]]",
        "FITTED_CS[\"F\",INVERSE_MT[PARAM_MT[\"Affine\"]],LOCAL_CS[\"L\"]]"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  for (const auto& [text, code] :
       {std::pair{"LOCAL_CS[\"L\",LOCAL_DATUM[\"D\",0],UNIT[\"m\",1e99999],"
                  "AXIS[\"X\",EAST]]",
                  "wkt.number"},
        std::pair{"LOCAL_CS[\"L\",LOCAL_DATUM[\"D\",0],UNIT[\"m\",1],AXIS["
                  "\"X\",SIDEWAYS]]",
                  "wkt.axis"},
        std::pair{
            R"(GEOGCS["G",DATUM["D",SPHEROID["S",6378137,298.257223563]],)"
            R"(PRIMEM["G",0],UNIT["degree",1]],)"
            R"(VERT_CS["H",VERT_DATUM["V",2005],UNIT["m",1]])",
            "wkt.compound"},
        std::pair{"LOCAL_CS[]", "wkt.arguments"},
        std::pair{"LOCAL_CS[\"L\",]", "wkt.arguments"},
        std::pair{"GEOGCS[\"G\",DATUM[\"D\",SPHEROID[\"S\",1,0],TOWGS84[1,2,3,"
                  "4,5,6]],PRIMEM[\"G\",0],UNIT[\"degree\",1]]",
                  "wkt.arguments"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto errors = cursiv::test::validationHelper(language.language, text);
    bool found = false;
    for (const auto& d : errors.diagnostics)
      if (d.code && d.code->isString() && d.code->string() == code)
        found = true;
    CHECK(found);
  }
}
}  // namespace native_regressions
